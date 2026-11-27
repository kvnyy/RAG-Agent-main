from __future__ import annotations

import hashlib
import uuid
from datetime import timedelta

from ..domain.models import Role, RunEvent, WorkspaceContext, utc_now


def new_id(prefix: str) -> str:
    return f"{prefix}_{uuid.uuid4().hex}"


def sha256_bytes(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def require_role(context: WorkspaceContext, needed: Role) -> None:
    from ..domain.errors import PermissionDeniedError

    if not context.can(needed):
        raise PermissionDeniedError(f"该操作需要 {needed.value} 角色")


class EventWriter:
    def __init__(self, repository):
        self.repository = repository

    def emit(self, run_id: str, event_type: str, data: dict) -> RunEvent:
        existing = self.repository.list_run_events(run_id)
        if (
            existing
            and event_type != "answer.delta"
            and existing[-1].event_type == event_type
            and existing[-1].data == data
        ):
            return existing[-1]
        sequence = existing[-1].sequence + 1 if existing else 1
        event = RunEvent(
            id=new_id("evt"),
            run_id=run_id,
            sequence=sequence,
            event_type=event_type,
            data=data,
            created_at=utc_now(),
        )
        self.repository.append_run_event(event)
        return event


def temporary_expiry(hours: int):
    return utc_now() + timedelta(hours=max(1, hours))
