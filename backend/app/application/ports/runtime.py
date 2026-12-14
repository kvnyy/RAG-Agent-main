from __future__ import annotations

from contextlib import AbstractContextManager
from datetime import datetime
from typing import Any, Protocol, runtime_checkable

from ...domain.models import WorkspaceContext


@runtime_checkable
class UnitOfWorkPort(Protocol):
    def __enter__(self) -> "UnitOfWorkPort": ...
    def __exit__(self, exc_type, exc_value, traceback) -> None: ...
    def commit(self) -> None: ...
    def rollback(self) -> None: ...


@runtime_checkable
class TransactionManagerPort(Protocol):
    def atomic(self) -> AbstractContextManager[UnitOfWorkPort]: ...


@runtime_checkable
class OutboxPort(Protocol):
    def append(self, event_id: str, event_type: str, payload: dict[str, Any]) -> None: ...


@runtime_checkable
class JobDispatcherPort(Protocol):
    def submit(self, event_id: str, event_type: str, payload: dict[str, Any]) -> None: ...


@runtime_checkable
class AuthorizationPort(Protocol):
    def context(self) -> WorkspaceContext: ...


@runtime_checkable
class ClockPort(Protocol):
    def now(self) -> datetime: ...


@runtime_checkable
class ReliableOutboxPort(OutboxPort, Protocol):
    def claim_outbox(
        self, event_id: str, worker_id: str, *, lease_seconds: int = 60, force: bool = False,
    ) -> dict[str, Any] | None: ...
    def mark_outbox_published(self, event_id: str, fencing_token: int) -> bool: ...
    def schedule_outbox_retry(
        self, event_id: str, fencing_token: int, error: str, *, permanent: bool = False,
    ) -> str: ...


@runtime_checkable
class JobExecutionPort(Protocol):
    def lease_job(
        self, event_id: str, event_type: str, aggregate_id: str, workspace_id: str,
        worker_id: str, *, lease_seconds: int = 60, trace_id: str = "",
    ) -> dict[str, Any] | None: ...
    def heartbeat_job(self, event_id: str, fencing_token: int, *, lease_seconds: int = 60) -> bool: ...
    def complete_job(self, event_id: str, fencing_token: int) -> None: ...
    def fail_job(
        self, event_id: str, fencing_token: int, error: str, *, permanent: bool = False,
    ) -> str: ...
