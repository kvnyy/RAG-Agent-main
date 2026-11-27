from __future__ import annotations

from datetime import datetime, timezone

from ..domain.ports import RepositoryPort


class JobRunner:
    def __init__(
        self,
        repository: RepositoryPort,
        ingestion,
        indexing,
        chat,
    ):
        self.repository = repository
        self.ingestion = ingestion
        self.indexing = indexing
        self.chat = chat

    def __call__(self, event_type: str, payload: dict) -> None:
        if event_type == "ingest_document":
            self.ingestion.run(payload["job_id"], payload["workspace_id"])
        elif event_type == "build_index":
            self.indexing.run_build(
                payload["index_id"],
                payload["workspace_id"],
                auto_activate=bool(payload.get("auto_activate", True)),
            )
        elif event_type == "chat_run":
            self.chat.run(payload["run_id"], payload["workspace_id"])
        elif event_type == "cleanup_temporary":
            self.cleanup_temporary()
        else:
            raise ValueError(f"未知任务类型: {event_type}")

    def cleanup_temporary(self) -> int:
        deleted = 0
        for kb in self.repository.list_expired_temporary_kbs(datetime.now(timezone.utc)):
            self.repository.soft_delete_knowledge_base(kb.id, kb.workspace_id)
            deleted += 1
        return deleted
