from __future__ import annotations

import hashlib
import json
from collections.abc import Callable
from dataclasses import dataclass, field
from datetime import datetime, timezone
from enum import StrEnum
from typing import Any


def utc_now() -> datetime:
    return datetime.now(timezone.utc)


class Role(StrEnum):
    PLATFORM_ADMIN = "platform_admin"
    WORKSPACE_ADMIN = "workspace_admin"
    EDITOR = "editor"
    VIEWER = "viewer"


ROLE_LEVEL = {
    Role.VIEWER: 10,
    Role.EDITOR: 20,
    Role.WORKSPACE_ADMIN: 30,
    Role.PLATFORM_ADMIN: 40,
}


@dataclass(frozen=True, slots=True)
class WorkspaceContext:
    workspace_id: str
    user_id: str
    role: Role
    display_name: str = ""
    csrf_token: str = ""

    def can(self, needed: Role) -> bool:
        return ROLE_LEVEL[self.role] >= ROLE_LEVEL[needed]


@dataclass(slots=True)
class KnowledgeBase:
    id: str
    workspace_id: str
    name: str
    description: str = ""
    is_temporary: bool = False
    expires_at: datetime | None = None
    active_index_version_id: str | None = None
    created_by: str = ""
    created_at: datetime = field(default_factory=utc_now)
    updated_at: datetime = field(default_factory=utc_now)
    deleted_at: datetime | None = None


class DocumentStatus(StrEnum):
    UPLOADED = "uploaded"
    PARSING = "parsing"
    CHUNKING = "chunking"
    READY = "ready"
    FAILED = "failed"
    DELETED = "deleted"


@dataclass(slots=True)
class Document:
    id: str
    workspace_id: str
    kb_id: str
    filename: str
    mime_type: str
    size_bytes: int
    content_hash: str
    status: DocumentStatus = DocumentStatus.UPLOADED
    current_version_id: str | None = None
    error: str = ""
    metadata: dict[str, Any] = field(default_factory=dict)
    created_at: datetime = field(default_factory=utc_now)
    updated_at: datetime = field(default_factory=utc_now)
    deleted_at: datetime | None = None


@dataclass(slots=True)
class DocumentVersion:
    id: str
    document_id: str
    version: int
    storage_key: str
    parsed_key: str = ""
    text_hash: str = ""
    page_count: int = 0
    metadata: dict[str, Any] = field(default_factory=dict)
    created_at: datetime = field(default_factory=utc_now)
    canonical_key: str = ""
    canonical_hash: str = ""
    canonical_schema_version: str = ""
    parser_name: str = ""
    parser_version: str = ""


@dataclass(slots=True)
class Chunk:
    id: str
    workspace_id: str
    kb_id: str
    document_id: str
    document_version_id: str
    ordinal: int
    text: str
    page: int | None = None
    section: str = ""
    metadata: dict[str, Any] = field(default_factory=dict)
    index_version_id: str | None = None

    def __post_init__(self) -> None:
        if self.index_version_id == "":
            raise ValueError("Chunk index ownership must be a stable ID or None")
        if self.ordinal < 0:
            raise ValueError("Chunk ordinal must be non-negative")

    @classmethod
    def create_index_owned(
        cls, index_version_id: str, workspace_id: str, kb_id: str, document_id: str,
        document_version_id: str, ordinal: int, text: str, chunker_hash: str,
        *, page: int | None = None, section: str = "", metadata: dict[str, Any] | None = None,
    ) -> "Chunk":
        if not index_version_id or not chunker_hash:
            raise ValueError("Owned chunks require index and chunker identities")
        text_hash = hashlib.sha256(text.encode("utf-8")).hexdigest()
        identity = {
            "index_version_id": index_version_id, "document_version_id": document_version_id,
            "chunker_hash": chunker_hash, "ordinal": ordinal, "text_hash": text_hash,
        }
        chunk_id = hashlib.sha256(
            json.dumps(identity, ensure_ascii=False, sort_keys=True, separators=(",", ":")).encode("utf-8")
        ).hexdigest()
        return cls(
            chunk_id, workspace_id, kb_id, document_id, document_version_id, ordinal, text,
            page, section, dict(metadata or {}), index_version_id,
        )


@dataclass(slots=True)
class OutboxMessage:
    id: str
    event_type: str
    payload: dict[str, Any]
    status: str = "pending"
    attempts: int = 0
    fencing_token: int = 0

    def transition(self, target: str) -> None:
        allowed = {
            "pending": {"publishing", "failed"},
            "publishing": {"published", "retry_scheduled", "failed"},
            "retry_scheduled": {"publishing", "failed"},
            "published": set(), "failed": set(),
        }
        if target not in allowed.get(self.status, set()):
            raise ValueError(f"Invalid Outbox transition: {self.status} -> {target}")
        self.status = target


@dataclass(slots=True)
class JobExecution:
    event_id: str
    event_type: str
    aggregate_id: str
    workspace_id: str
    status: str = "leased"
    attempt: int = 1
    fencing_token: int = 1

    @property
    def terminal(self) -> bool:
        return self.status in {"succeeded", "failed", "cancelled"}

    def transition(self, target: str) -> None:
        allowed = {
            "leased": {"running", "cancelled"},
            "running": {"succeeded", "retry_scheduled", "failed", "cancelled"},
            "retry_scheduled": {"leased", "failed", "cancelled"},
            "succeeded": set(), "failed": set(), "cancelled": set(),
        }
        if target not in allowed.get(self.status, set()):
            raise ValueError(f"Invalid JobExecution transition: {self.status} -> {target}")
        self.status = target


class JobStatus(StrEnum):
    QUEUED = "queued"
    RUNNING = "running"
    SUCCEEDED = "succeeded"
    FAILED = "failed"
    CANCELLED = "cancelled"


@dataclass(slots=True)
class IngestionJob:
    id: str
    workspace_id: str
    kb_id: str
    document_id: str
    status: JobStatus = JobStatus.QUEUED
    progress: int = 0
    stage: str = "queued"
    error: str = ""
    created_at: datetime = field(default_factory=utc_now)
    updated_at: datetime = field(default_factory=utc_now)
    document_version_id: str = ""
    config_snapshot: dict[str, Any] = field(default_factory=dict)


class IndexStatus(StrEnum):
    BUILDING = "building"
    READY = "ready"
    ACTIVE = "active"
    FAILED = "failed"
    SUPERSEDED = "superseded"


@dataclass(slots=True)
class IndexVersion:
    id: str
    workspace_id: str
    kb_id: str
    status: IndexStatus
    profile_id: str
    profile_snapshot: dict[str, Any]
    manifest: dict[str, Any] = field(default_factory=dict)
    created_at: datetime = field(default_factory=utc_now)
    activated_at: datetime | None = None
    error: str = ""
    input_hash: str = ""
    input_source: str = "snapshot"


@dataclass(frozen=True, slots=True)
class IndexVersionSource:
    index_version_id: str
    document_version_id: str
    position: int
    canonical_hash: str

    def __post_init__(self) -> None:
        if self.position < 0 or not self.document_version_id or not self.canonical_hash:
            raise ValueError("Invalid frozen index source")


@dataclass(slots=True)
class ConfigProfile:
    id: str
    workspace_id: str
    profile_type: str
    name: str
    version: int
    status: str
    config: dict[str, Any]
    is_active: bool = False
    secret_values: dict[str, str] = field(default_factory=dict)
    created_at: datetime = field(default_factory=utc_now)


@dataclass(slots=True)
class RunScope:
    knowledge_base_ids: list[str] = field(default_factory=list)
    document_ids: list[str] = field(default_factory=list)
    temporary_knowledge_base_ids: list[str] = field(default_factory=list)
    tags: list[str] = field(default_factory=list)

    def all_kb_ids(self) -> list[str]:
        return list(dict.fromkeys(self.knowledge_base_ids + self.temporary_knowledge_base_ids))


@dataclass(slots=True)
class RagRequest:
    workspace_id: str
    user_id: str
    question: str
    scope: RunScope
    session_id: str | None = None
    history: list[dict[str, str]] = field(default_factory=list)
    profile_overrides: dict[str, str] = field(default_factory=dict)
    max_context_tokens: int = 6000


@dataclass(slots=True)
class Evidence:
    chunk_id: str
    document_id: str
    document_version_id: str
    document_name: str
    text: str
    score: float
    page: int | None = None
    section: str = ""
    metadata: dict[str, Any] = field(default_factory=dict)

    def citation(self, index: int) -> "Citation":
        return Citation(
            index=index,
            chunk_id=self.chunk_id,
            document_id=self.document_id,
            document_version_id=self.document_version_id,
            document_name=self.document_name,
            page=self.page,
            section=self.section,
            quote=self.text[:400],
            score=self.score,
        )


@dataclass(frozen=True, slots=True)
class Citation:
    index: int
    chunk_id: str
    document_id: str
    document_version_id: str
    document_name: str
    page: int | None
    section: str
    quote: str
    score: float


@dataclass(slots=True)
class RagState:
    request: RagRequest
    rewritten_question: str = ""
    query_type: str = "semantic_qa"
    complexity_dimensions: dict[str, str] = field(default_factory=dict)
    route_reason: str = ""
    evidence: list[Evidence] = field(default_factory=list)
    context: str = ""
    answer: str = ""
    citations: list[Citation] = field(default_factory=list)
    trace: list[dict[str, Any]] = field(default_factory=list)
    config_snapshot: dict[str, Any] = field(default_factory=dict)
    retrieval_rounds: int = 0
    event_sink: Callable[[str, dict[str, Any]], None] | None = None
    answer_streamed: bool = False


@dataclass(slots=True)
class ChatRun:
    id: str
    workspace_id: str
    session_id: str
    user_id: str
    question: str
    scope: dict[str, Any]
    status: str
    config_snapshot_id: str = ""
    answer: str = ""
    citations: list[dict[str, Any]] = field(default_factory=list)
    error: str = ""
    created_at: datetime = field(default_factory=utc_now)
    completed_at: datetime | None = None
    lease_owner: str = ""
    lease_until: datetime | None = None
    fencing_token: int = 0

    def validate_terminal(self) -> None:
        if self.status in {"succeeded", "failed", "cancelled"}:
            if self.completed_at is None:
                raise ValueError("Terminal ChatRun requires completed_at")
            if self.status == "succeeded" and not self.answer:
                raise ValueError("Succeeded ChatRun requires an answer")


@dataclass(slots=True)
class RunEvent:
    id: str
    run_id: str
    sequence: int
    event_type: str
    data: dict[str, Any]
    created_at: datetime = field(default_factory=utc_now)
