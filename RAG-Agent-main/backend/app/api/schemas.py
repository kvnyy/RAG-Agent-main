from __future__ import annotations

from datetime import datetime
from typing import Any, Literal

from pydantic import BaseModel, Field, field_validator


class KnowledgeBaseCreate(BaseModel):
    name: str = Field(min_length=1, max_length=200)
    description: str = Field(default="", max_length=2000)


class KnowledgeBaseOut(BaseModel):
    id: str
    workspace_id: str
    name: str
    description: str
    is_temporary: bool
    expires_at: datetime | None
    active_index_version_id: str | None
    created_at: datetime
    updated_at: datetime


class DocumentOut(BaseModel):
    id: str
    workspace_id: str
    kb_id: str
    filename: str
    mime_type: str
    size_bytes: int
    content_hash: str
    status: str
    current_version_id: str | None
    error: str
    metadata: dict[str, Any]
    created_at: datetime
    updated_at: datetime


class JobOut(BaseModel):
    id: str
    workspace_id: str
    kb_id: str
    document_id: str
    status: str
    progress: int
    stage: str
    error: str
    created_at: datetime
    updated_at: datetime


class UploadItem(BaseModel):
    document: DocumentOut
    job: JobOut | None
    duplicate: bool


class UploadBatchOut(BaseModel):
    knowledge_base_id: str
    items: list[UploadItem]


class TemporaryUploadOut(UploadBatchOut):
    expires_at: datetime


class IndexBuildCreate(BaseModel):
    profile_id: str | None = None
    auto_activate: bool = True


class IndexOut(BaseModel):
    id: str
    workspace_id: str
    kb_id: str
    status: str
    profile_id: str
    profile_snapshot: dict[str, Any]
    manifest: dict[str, Any]
    created_at: datetime
    activated_at: datetime | None
    error: str


class RunScopeIn(BaseModel):
    knowledge_base_ids: list[str] = Field(default_factory=list)
    document_ids: list[str] = Field(default_factory=list)
    temporary_knowledge_base_ids: list[str] = Field(default_factory=list)
    tags: list[str] = Field(default_factory=list)


class ChatRunCreate(BaseModel):
    question: str = Field(min_length=1, max_length=20000)
    scope: RunScopeIn
    session_id: str | None = None
    profile_overrides: dict[str, str] = Field(default_factory=dict)
    max_context_tokens: int = Field(default=6000, ge=500, le=50000)

    @field_validator("question")
    @classmethod
    def question_not_blank(cls, value: str) -> str:
        if not value.strip():
            raise ValueError("问题不能为空")
        return value


class ChatRunOut(BaseModel):
    id: str
    workspace_id: str
    session_id: str
    user_id: str
    question: str
    status: str
    config_snapshot_id: str
    answer: str
    citations: list[dict[str, Any]]
    error: str
    created_at: datetime
    completed_at: datetime | None
    generation_mode: str = "local"
    model_name: str = "本地知识引擎"
    model_backend: str = "extractive"
    duration_ms: int | None = None


class ConfigProfileCreate(BaseModel):
    profile_type: Literal["model", "index", "retrieval", "workflow", "prompt", "domain"]
    name: str = Field(min_length=1, max_length=200)
    config: dict[str, Any]
    secrets: dict[str, str] = Field(default_factory=dict)
    activate: bool = False


class ConfigProfileUpdate(BaseModel):
    config: dict[str, Any]
    secrets: dict[str, str] = Field(default_factory=dict)
    activate: bool = True


class ConfigProfileOut(BaseModel):
    id: str
    workspace_id: str
    profile_type: str
    name: str
    version: int
    status: str
    config: dict[str, Any]
    is_active: bool
    secret_keys: list[str]
    secret_values: dict[str, str]
    created_at: datetime


class FeedbackCreate(BaseModel):
    run_id: str | None = None
    citation_id: str | None = None
    reason: str = Field(min_length=1, max_length=200)
    note: str = Field(default="", max_length=4000)
    expected_answer: str = Field(default="", max_length=10000)


class FeedbackOut(BaseModel):
    id: str
    status: str = "recorded"


class PromoteTemporaryRequest(BaseModel):
    temporary_kb_id: str
    target_name: str = Field(min_length=1, max_length=200)


class SessionOut(BaseModel):
    authenticated: bool
    auth_mode: str
    workspace_id: str
    user_id: str
    display_name: str
    role: str
    csrf_token: str


class ErrorEnvelope(BaseModel):
    code: str
    message: str
    details: dict[str, Any] = Field(default_factory=dict)
    request_id: str = ""
