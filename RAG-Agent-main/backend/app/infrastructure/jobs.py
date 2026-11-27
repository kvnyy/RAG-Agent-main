from __future__ import annotations

import logging
import threading
from concurrent.futures import ThreadPoolExecutor
from typing import Callable

logger = logging.getLogger(__name__)
JobHandler = Callable[[str, dict], None]


class ImmediateJobDispatcher:
    def __init__(self, handler: JobHandler, repository=None):
        self.handler = handler
        self.repository = repository

    def submit(self, event_id: str, event_type: str, payload: dict) -> None:
        try:
            self.handler(event_type, payload)
            if self.repository:
                self.repository.mark_outbox_done(event_id)
        except Exception as exc:
            if self.repository:
                self.repository.mark_outbox_done(event_id, str(exc))
            raise


class ThreadJobDispatcher:
    def __init__(self, handler: JobHandler, repository=None, max_workers: int = 4):
        self.handler = handler
        self.repository = repository
        self.executor = ThreadPoolExecutor(max_workers=max_workers, thread_name_prefix="rag-job")

    def submit(self, event_id: str, event_type: str, payload: dict) -> None:
        try:
            self.executor.submit(self._run, event_id, event_type, payload)
            if self.repository:
                self.repository.mark_outbox_done(event_id)
        except Exception as exc:
            if self.repository:
                self.repository.mark_outbox_done(event_id, str(exc))
            raise

    def _run(self, event_id: str, event_type: str, payload: dict) -> None:
        try:
            self.handler(event_type, payload)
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
    def __init__(self, repository, dispatcher):
        self.repository = repository
        self.dispatcher = dispatcher
        self._stop = threading.Event()
        self._thread: threading.Thread | None = None

    def dispatch_pending(self) -> int:
        count = 0
        for event in self.repository.list_pending_outbox():
            try:
                self.dispatcher.submit(event["id"], event["event_type"], event["payload"])
                self.repository.mark_outbox_done(event["id"])
                count += 1
            except Exception as exc:
                self.repository.mark_outbox_done(event["id"], str(exc))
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
