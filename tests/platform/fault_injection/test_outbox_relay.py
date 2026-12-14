from __future__ import annotations

from backend.app.infrastructure.database import create_database
from backend.app.infrastructure.jobs import OutboxRelay, PermanentJobError
from backend.app.infrastructure.repositories import SqlAlchemyRepository


def repository(tmp_path):
    _engine, sessions = create_database(f"sqlite:///{tmp_path / 'fault.db'}")
    return SqlAlchemyRepository(sessions)


def test_outbox_is_at_least_once_when_acceptance_ack_crashes(tmp_path):
    repo = repository(tmp_path)
    repo.append_outbox("evt", "chat_run", {"run_id": "r", "workspace_id": "w"})
    accepted = []

    class CrashAfterAccept:
        def __init__(self):
            self.calls = 0

        def submit(self, event_id, event_type, payload):
            accepted.append(event_id)
            self.calls += 1
            if self.calls == 1:
                raise RuntimeError("ack lost")

    dispatcher = CrashAfterAccept()
    relay = OutboxRelay(repo, dispatcher)
    assert relay.dispatch_pending(now=True) == 0
    assert repo.get_outbox("evt")["status"] == "retry_scheduled"
    assert relay.dispatch_pending(now=True) == 1
    assert accepted == ["evt", "evt"]
    assert repo.get_outbox("evt")["status"] == "published"


def test_outbox_expired_lease_recovers_and_old_publisher_is_fenced(tmp_path):
    repo = repository(tmp_path)
    repo.append_outbox("evt", "build_index", {"index_id": "i", "workspace_id": "w"})
    first = repo.claim_outbox("evt", "worker-a", lease_seconds=0)
    second = repo.claim_outbox("evt", "worker-b", lease_seconds=60)
    assert first["fencing_token"] < second["fencing_token"]
    assert repo.mark_outbox_published("evt", first["fencing_token"]) is False
    assert repo.mark_outbox_published("evt", second["fencing_token"]) is True


def test_outbox_permanent_error_and_max_attempts_are_terminal(tmp_path):
    repo = repository(tmp_path)
    repo.append_outbox("permanent", "unknown", {}, max_attempts=5)
    repo.append_outbox("attempts", "chat_run", {}, max_attempts=1)

    class Dispatcher:
        def submit(self, event_id, _event_type, _payload):
            if event_id == "permanent":
                raise PermanentJobError("unknown envelope")
            raise RuntimeError("temporary")

    relay = OutboxRelay(repo, Dispatcher())
    relay.dispatch_pending(now=True)
    assert repo.get_outbox("permanent")["status"] == "failed"
    assert repo.get_outbox("permanent")["error_code"] == "permanent_dispatch_error"
    assert repo.get_outbox("attempts")["status"] == "failed"
    assert repo.get_outbox("attempts")["attempts"] == 1
