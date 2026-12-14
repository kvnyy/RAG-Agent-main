from __future__ import annotations

import pytest

from backend.app.application.operations import JobRunner
from backend.app.domain.errors import FencingError
from backend.app.domain.models import ChatRun, RunEvent, utc_now
from backend.app.infrastructure.database import create_database
from backend.app.infrastructure.repositories import SqlAlchemyRepository


def repository(tmp_path):
    _engine, sessions = create_database(f"sqlite:///{tmp_path / 'chat.db'}")
    return SqlAlchemyRepository(sessions)


def test_job_execution_terminal_duplicate_is_noop(tmp_path):
    repo = repository(tmp_path)
    calls = []

    class Handler:
        def run(self, job_id, workspace_id):
            calls.append((job_id, workspace_id))

    runner = JobRunner(repo, Handler(), None, None)
    payload = {"job_id": "j", "workspace_id": "w", "_event_id": "evt"}
    runner("ingest_document", payload)
    runner("ingest_document", payload)
    assert calls == [("j", "w")]
    assert repo.get_job_execution("evt")["status"] == "succeeded"


def test_expired_worker_cannot_complete_new_workers_execution(tmp_path):
    repo = repository(tmp_path)
    old = repo.lease_job("evt", "chat_run", "r", "w", "worker-a", lease_seconds=0)
    new = repo.lease_job("evt", "chat_run", "r", "w", "worker-b", lease_seconds=60)
    assert new["fencing_token"] > old["fencing_token"]
    with pytest.raises(FencingError):
        repo.complete_job("evt", old["fencing_token"])
    repo.complete_job("evt", new["fencing_token"])
    assert repo.get_job_execution("evt")["status"] == "succeeded"


def test_chat_answer_and_completion_events_commit_atomically(tmp_path):
    repo = repository(tmp_path)
    run = ChatRun(id="r", workspace_id="w", session_id="s", user_id="u", question="q", scope={}, status="running")
    repo.save_chat_run(run)
    lease = repo.lease_job("evt", "chat_run", "r", "w", "worker-a", lease_seconds=60)
    run.answer = "answer"
    run.status = "succeeded"
    run.completed_at = utc_now()
    events = [
        RunEvent("e1", "r", 0, "answer.completed", {"answer": "answer"}),
        RunEvent("e2", "r", 0, "run.completed", {"status": "succeeded"}),
    ]
    assert repo.complete_chat_run(run, events, fencing_token=lease["fencing_token"]) is True
    stored = repo.get_chat_run("r", "w")
    assert stored.answer == "answer" and stored.status == "succeeded"
    assert [item.event_type for item in repo.list_run_events("r")] == ["answer.completed", "run.completed"]
    assert repo.complete_chat_run(run, events, fencing_token=lease["fencing_token"]) is False
    assert len(repo.list_run_events("r")) == 2
