from __future__ import annotations

import hashlib
import inspect
import logging
import os
import threading
import uuid
from datetime import datetime, timezone

from ..domain.errors import FencingError, PermanentJobError
from ..domain.ports import RepositoryPort

logger = logging.getLogger(__name__)


class JobRunner:
    """Versioned envelope validation, explicit handlers and fenced at-least-once execution."""

    def __init__(self, repository: RepositoryPort, ingestion, indexing, chat, *, project_builds=None, lease_seconds: int = 60):
        self.repository = repository
        self.ingestion = ingestion
        self.indexing = indexing
        self.chat = chat
        self.lease_seconds = lease_seconds
        self.project_builds = project_builds
        self.worker_id = f"worker-{os.getpid()}-{uuid.uuid4().hex[:8]}"
        self.handlers = {
            "ingest_document": self._run_ingestion,
            "build_index": self._run_index,
            "chat_run": self._run_chat,
            "cleanup_temporary": self._run_cleanup,
            "project_build": self._run_project_build,
        }

    @staticmethod
    def _aggregate(event_type: str, payload: dict) -> str:
        key = {"ingest_document": "job_id", "build_index": "index_id", "chat_run": "run_id", "project_build": "build_id"}.get(event_type)
        return str(payload.get(key, "temporary-cleanup") if key else "temporary-cleanup")

    @staticmethod
    def _invoke(handler, *args, fencing_token: int, **kwargs):
        if "fencing_token" in inspect.signature(handler).parameters:
            kwargs["fencing_token"] = fencing_token
        return handler(*args, **kwargs)

    def _run_ingestion(self, payload: dict, token: int) -> None:
        self._invoke(self.ingestion.run, payload["job_id"], payload["workspace_id"], fencing_token=token)

    def _run_index(self, payload: dict, token: int) -> None:
        self._invoke(
            self.indexing.run_build, payload["index_id"], payload["workspace_id"],
            auto_activate=bool(payload.get("auto_activate", True)), fencing_token=token,
        )

    def _run_chat(self, payload: dict, token: int) -> None:
        self._invoke(self.chat.run, payload["run_id"], payload["workspace_id"], fencing_token=token)

    def _run_cleanup(self, _payload: dict, _token: int) -> None:
        self.cleanup_temporary()

    def _run_project_build(self, payload: dict, token: int) -> None:
        if self.project_builds is None:
            raise PermanentJobError("项目构建服务未配置")
        self.project_builds.run(payload["build_id"], payload["workspace_id"], fencing_token=token)

    def __call__(self, event_type: str, payload: dict) -> None:
        if payload.get("_schema_version", "1.0") != "1.0":
            raise PermanentJobError("Unsupported job envelope schema_version")
        handler = self.handlers.get(event_type)
        if handler is None:
            raise PermanentJobError(f"未知任务类型: {event_type}")
        aggregate = self._aggregate(event_type, payload)
        workspace_id = str(payload.get("workspace_id", ""))
        event_id = str(payload.get("_event_id") or "")
        if not event_id:
            digest = hashlib.sha256(f"{event_type}:{aggregate}".encode()).hexdigest()[:32]
            event_id = f"legacy_{digest}"
        trace_id = str(payload.get("_trace_id") or event_id)
        execution = self.repository.lease_job(
            event_id, event_type, aggregate, workspace_id, self.worker_id,
            lease_seconds=self.lease_seconds, trace_id=trace_id,
        )
        if execution is None:
            return
        token = int(execution["fencing_token"])
        started = datetime.now(timezone.utc)
        stop = threading.Event()

        def heartbeat():
            while not stop.wait(max(1, self.lease_seconds // 3)):
                if not self.repository.heartbeat_job(event_id, token, lease_seconds=self.lease_seconds):
                    return

        heartbeat_thread = threading.Thread(target=heartbeat, name=f"heartbeat-{event_id}", daemon=True)
        heartbeat_thread.start()
        self._log("running", event_id, event_type, aggregate, workspace_id, execution["attempt"], trace_id, started)
        try:
            handler(payload, token)
        except FencingError:
            # A newer worker owns the aggregate; stale workers must not alter its execution state.
            return
        except PermanentJobError as exc:
            self.repository.fail_job(event_id, token, str(exc), permanent=True)
            self._log("failed", event_id, event_type, aggregate, workspace_id, execution["attempt"], trace_id, started, "permanent_job_error")
            raise
        except Exception as exc:
            status = self.repository.fail_job(event_id, token, str(exc))
            self._log(status, event_id, event_type, aggregate, workspace_id, execution["attempt"], trace_id, started, type(exc).__name__)
            raise
        else:
            self.repository.complete_job(event_id, token)
            self._log("succeeded", event_id, event_type, aggregate, workspace_id, execution["attempt"], trace_id, started)
        finally:
            stop.set()
            heartbeat_thread.join(timeout=1)

    @staticmethod
    def _log(status, event_id, event_type, aggregate, workspace_id, attempt, trace_id, started, error_code=""):
        duration = (datetime.now(timezone.utc) - started).total_seconds() * 1000
        logger.info("job_state", extra={"rag_job": {
            "event_id": event_id, "job_type": event_type, "aggregate_id": aggregate,
            "workspace_id": workspace_id, "attempt": attempt, "trace_id": trace_id,
            "status": status, "duration_ms": round(duration, 3), "error_code": error_code,
        }})

    def cleanup_temporary(self) -> int:
        deleted = 0
        for kb in self.repository.list_expired_temporary_kbs(datetime.now(timezone.utc)):
            self.repository.soft_delete_knowledge_base(kb.id, kb.workspace_id)
            deleted += 1
        return deleted
