from __future__ import annotations

from dataclasses import dataclass, field
from typing import Any, Mapping

from .base import SCHEMA_VERSION, ContractError, require_schema_version
from .retrieval import EvidenceSet


@dataclass(frozen=True, slots=True)
class GenerationContext:
    question: str
    history: tuple[Mapping[str, str], ...]
    rendered_context: str
    context_evidence_ids: tuple[str, ...]
    token_count: int
    dropped_evidence_ids: tuple[str, ...] = ()


@dataclass(frozen=True, slots=True)
class PromptRequest:
    system_prompt: str
    user_prompt: str
    max_tokens: int = 1000
    metadata: Mapping[str, Any] = field(default_factory=dict)


@dataclass(frozen=True, slots=True)
class RawGeneration:
    text: str
    model: str = "unknown"
    usage: Mapping[str, int] = field(default_factory=dict)
    streamed: bool = False
    log_probs: tuple[float, ...] | None = None


@dataclass(frozen=True, slots=True)
class GenerationResult:
    answer: str
    used_evidence_ids: tuple[str, ...] = ()
    model_usage: Mapping[str, int] = field(default_factory=dict)
    trace: tuple[Mapping[str, Any], ...] = ()
    streamed: bool = False
    schema_version: str = SCHEMA_VERSION

    def __post_init__(self) -> None:
        require_schema_version(self.schema_version)
        if len(set(self.used_evidence_ids)) != len(self.used_evidence_ids):
            raise ContractError("used_evidence_ids must be unique")

    def validate_against(self, evidence: EvidenceSet, context_ids: tuple[str, ...] | None = None) -> None:
        allowed = set(context_ids) if context_ids is not None else set(evidence.evidence_ids)
        unknown = set(self.used_evidence_ids) - allowed
        if unknown:
            raise ContractError(f"GenerationResult contains unknown evidence IDs: {sorted(unknown)}")


@dataclass(frozen=True, slots=True)
class Citation:
    evidence_id: str
    chunk_id: str
    document_id: str
    document_version_id: str
    index: int = 0
    document_name: str = ""
    page: int | None = None
    section: str = ""
    quote: str = ""
    score: float = 0.0

    def __post_init__(self) -> None:
        if not self.evidence_id:
            raise ContractError("Citation evidence_id is required")
