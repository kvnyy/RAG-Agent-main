from __future__ import annotations

from dataclasses import dataclass, field
from typing import Any, Mapping

from .base import SCHEMA_VERSION, ContractError, require_schema_version


@dataclass(frozen=True, slots=True)
class QueryContext:
    question: str
    workspace_id: str
    user_id: str
    knowledge_base_ids: tuple[str, ...] = ()
    document_ids: tuple[str, ...] = ()
    tags: tuple[str, ...] = ()
    history: tuple[Mapping[str, str], ...] = ()
    budgets: Mapping[str, int] = field(default_factory=dict)
    schema_version: str = SCHEMA_VERSION

    def __post_init__(self) -> None:
        require_schema_version(self.schema_version)
        if not self.question.strip() or not self.workspace_id or not self.user_id:
            raise ContractError("QueryContext question, workspace_id and user_id are required")


@dataclass(frozen=True, slots=True)
class IndexFilter:
    workspace_id: str
    index_version_ids: tuple[str, ...]
    document_version_ids: tuple[str, ...]
    knowledge_base_ids: tuple[str, ...] = ()
    document_ids: tuple[str, ...] = ()
    tags: tuple[str, ...] = ()


@dataclass(frozen=True, slots=True)
class ResolvedScope:
    workspace_id: str
    user_id: str
    index_version_ids: tuple[str, ...]
    document_version_ids: tuple[str, ...]
    knowledge_base_ids: tuple[str, ...] = ()
    document_ids: tuple[str, ...] = ()
    tags: tuple[str, ...] = ()

    def __post_init__(self) -> None:
        if not self.workspace_id or not self.user_id:
            raise ContractError("ResolvedScope requires server identity")
        if len(set(self.index_version_ids)) != len(self.index_version_ids):
            raise ContractError("ResolvedScope index IDs must be unique")

    def index_filter(self) -> IndexFilter:
        return IndexFilter(
            self.workspace_id, self.index_version_ids, self.document_version_ids,
            self.knowledge_base_ids, self.document_ids, self.tags,
        )


@dataclass(frozen=True, slots=True)
class RetrievalPlan:
    original_question: str
    queries: tuple[str, ...]
    route: str
    scope: ResolvedScope
    top_k: int = 10
    candidate_limit: int = 30
    metadata: Mapping[str, Any] = field(default_factory=dict)

    def __post_init__(self) -> None:
        if not self.queries or self.top_k <= 0 or self.candidate_limit <= 0:
            raise ContractError("RetrievalPlan requires queries and positive limits")


@dataclass(frozen=True, slots=True)
class EvidenceCandidate:
    evidence_id: str
    chunk_id: str
    document_id: str
    document_version_id: str
    index_version_id: str
    text: str
    retriever: str
    raw_score: float
    normalized_score: float = 0.0
    document_name: str = ""
    page: int | None = None
    section: str = ""
    provenance: Mapping[str, Any] = field(default_factory=dict)
    metadata: Mapping[str, Any] = field(default_factory=dict)

    def __post_init__(self) -> None:
        if not self.evidence_id or not self.chunk_id or not self.document_version_id:
            raise ContractError("EvidenceCandidate requires stable evidence/chunk/version IDs")
        if not self.index_version_id:
            raise ContractError("EvidenceCandidate index_version_id is required")


@dataclass(frozen=True, slots=True)
class EvidenceSet:
    candidates: tuple[EvidenceCandidate, ...] = ()
    trace: tuple[Mapping[str, Any], ...] = ()
    estimated_tokens: int = 0

    def by_id(self) -> dict[str, EvidenceCandidate]:
        return {candidate.evidence_id: candidate for candidate in self.candidates}

    @property
    def evidence_ids(self) -> tuple[str, ...]:
        return tuple(candidate.evidence_id for candidate in self.candidates)
