from __future__ import annotations

import logging
import os
import threading
import uuid
from concurrent.futures import ThreadPoolExecutor
from typing import Callable

from ..domain.errors import PermanentJobError

logger = logging.getLogger(__name__)
JobHandler = Callable[[str, dict], None]


def _envelope(event_id: str, event_type: str, payload: dict) -> dict:
    aggregate_id = str(payload.get("job_id") or payload.get("index_id") or payload.get("run_id") or payload.get("build_id") or "")
    return {
        **payload,
        "_schema_version": "1.0",
        "_event_id": event_id,
        "_event_type": event_type,
        "_idempotency_key": event_id,
        "_aggregate_id": aggregate_id,
        "_trace_id": event_id,
    }


class ImmediateJobDispatcher:
    def __init__(self, handler: JobHandler, repository=None):
        self.handler = handler
        self.repository = repository

    def submit(self, event_id: str, event_type: str, payload: dict) -> None:
        # Acceptance means the synchronous handler returned. The caller owns Outbox acknowledgement.
        self.handler(event_type, _envelope(event_id, event_type, payload))


class ThreadJobDispatcher:
    def __init__(self, handler: JobHandler, repository=None, max_workers: int = 4):
        self.handler = handler
        self.repository = repository
        self.executor = ThreadPoolExecutor(max_workers=max_workers, thread_name_prefix="rag-job")

    def submit(self, event_id: str, event_type: str, payload: dict) -> None:
        # Future submission is the acceptance boundary; execution is idempotent in JobRunner.
        self.executor.submit(self._run, event_id, event_type, payload)

    def _run(self, event_id: str, event_type: str, payload: dict) -> None:
        try:
            self.handler(event_type, _envelope(event_id, event_type, payload))
            logger.info("任务完成 event_id=%s type=%s", event_id, event_type)
        except Exception:
            logger.exception("任务失败 event_id=%s type=%s", event_id, event_type)

    def close(self) -> None:
        self.executor.shutdown(wait=False, cancel_futures=False)


class CeleryJobDispatcher:
    def __init__(self, repository=None):
        self.repository = repository

    def submit(self, event_id: str, event_type: str, payload: dict) -> None:
        from .celery_app import execute_outbox_event
        execute_outbox_event.delay(event_id, event_type, payload)


class OutboxRelay:
    def __init__(self, repository, dispatcher, *, worker_id: str = "", lease_seconds: int = 60):
        self.repository = repository
        self.dispatcher = dispatcher
        self.worker_id = worker_id or f"relay-{os.getpid()}-{uuid.uuid4().hex[:8]}"
        self.lease_seconds = lease_seconds
        self._stop = threading.Event()
        self._thread: threading.Thread | None = None

    def dispatch_pending(self, now: bool = False) -> int:
        count = 0
        for candidate in self.repository.list_pending_outbox(force=now):
            event = self.repository.claim_outbox(
                candidate["id"], self.worker_id, lease_seconds=self.lease_seconds, force=now,
            )
            if event is None:
                continue
            try:
                self.dispatcher.submit(event["id"], event["event_type"], event["payload"])
            except PermanentJobError as exc:
                self.repository.schedule_outbox_retry(
                    event["id"], event["fencing_token"], str(exc), permanent=True,
                )
            except Exception as exc:
                self.repository.schedule_outbox_retry(
                    event["id"], event["fencing_token"], str(exc),
                )
            else:
                # Published only after the dispatcher accepted the versioned message.
                if self.repository.mark_outbox_published(event["id"], event["fencing_token"]):
                    count += 1
        return count

    def start(self) -> None:
        if self._thread and self._thread.is_alive():
            return
        self._thread = threading.Thread(target=self._loop, name="outbox-relay", daemon=True)
        self._thread.start()

    def _loop(self) -> None:
        while not self._stop.wait(10):
            try:
                self.dispatch_pending()
            except Exception:
                logger.exception("Outbox 中继失败")

    def close(self) -> None:
        self._stop.set()
        if self._thread:
            self._thread.join(timeout=1)
