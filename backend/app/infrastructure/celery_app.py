from __future__ import annotations

import os

from celery import Celery

celery_app = Celery(
    "rag_platform",
    broker=os.getenv("REDIS_URL", "redis://localhost:6379/0"),
    backend=os.getenv("REDIS_URL", "redis://localhost:6379/0"),
)
celery_app.conf.update(
    task_track_started=True,
    task_acks_late=True,
    worker_prefetch_multiplier=1,
    task_serializer="json",
    result_serializer="json",
    accept_content=["json"],
)


@celery_app.task(name="rag_platform.execute_outbox_event")
def execute_outbox_event(event_id: str, event_type: str, payload: dict):
    from .celery_tasks import run_event
    from .jobs import _envelope
    run_event(event_type, _envelope(event_id, event_type, payload))
    return {"ok": True, "event_id": event_id}
