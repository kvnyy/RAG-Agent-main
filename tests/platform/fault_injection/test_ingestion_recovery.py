from __future__ import annotations

from types import SimpleNamespace

import pytest

from backend.app.application.knowledge import IngestionService
from backend.app.domain.errors import ConflictError
from backend.app.domain.models import DocumentStatus, IngestionJob, JobStatus


class Repository:
    def __init__(self):
        self.job = IngestionJob(
            id="j", workspace_id="w", kb_id="kb", document_id="d",
            document_version_id="v-original", status=JobStatus.RUNNING,
        )
        self.document = SimpleNamespace(
            id="d", current_version_id="v-new", status=DocumentStatus.CHUNKING,
            metadata={}, filename="new.txt", size_bytes=1,
        )
        self.version = SimpleNamespace(
            id="v-original", document_id="d", storage_key="documents/v-original/source.txt",
            parsed_key="", text_hash="", page_count=0, metadata={},
        )

    def get_ingestion_job(self, _job_id, _workspace_id):
        return self.job

    def get_document(self, _document_id, _workspace_id):
        return self.document

    def get_document_version(self, version_id):
        return self.version if version_id == "v-original" else None

    def save_ingestion_job(self, _job):
        pass


def test_ingestion_uses_frozen_job_version_and_refuses_stale_ready_publish():
    repo = Repository()
    service = IngestionService(repo, None, None, None, SimpleNamespace(emit=lambda *_args: None))
    with pytest.raises(ConflictError, match="current version"):
        service.run("j", "w")
    assert repo.job.status != JobStatus.SUCCEEDED


def test_completed_ingestion_exits_before_external_writes():
    repo = Repository()
    repo.job.status = JobStatus.SUCCEEDED
    service = IngestionService(repo, None, None, None, SimpleNamespace(emit=lambda *_args: None))
    service.run("j", "w")
