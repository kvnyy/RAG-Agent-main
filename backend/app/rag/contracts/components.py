from __future__ import annotations

from dataclasses import dataclass, field
from typing import Any, Mapping, Protocol, Sequence, runtime_checkable

from .base import ContractError
from .documents import CanonicalDocument, ParsedDocument, RawDocument, SourceReference
from .generation import Citation, GenerationResult
from .indexing import ChunkDraft
from .retrieval import EvidenceCandidate, EvidenceSet, QueryContext, ResolvedScope, RetrievalPlan


@dataclass(frozen=True, slots=True)
class ComponentDescriptor:
    kind: str
    name: str
    contract_version: str
    version: str
    config_schema: Mapping[str, Any] = field(default_factory=dict)
    description: str = ""

    def __post_init__(self) -> None:
        if not self.kind or not self.name:
            raise ContractError("Component kind and name are required")
        if not self.contract_version or not self.version:
            raise ContractError("Component contract_version and version are required")


@runtime_checkable
class Reader(Protocol):
    def read(self, source: SourceReference) -> RawDocument: ...


@runtime_checkable
class Parser(Protocol):
    def parse(self, document: RawDocument) -> ParsedDocument: ...


@runtime_checkable
class MetadataExtractor(Protocol):
    def extract(self, raw: RawDocument, parsed: ParsedDocument) -> Mapping[str, Any]: ...


@runtime_checkable
class DocumentNormalizer(Protocol):
    def normalize(
        self, parsed: ParsedDocument, metadata: Mapping[str, Any], document_version_id: str
    ) -> CanonicalDocument: ...


@runtime_checkable
class Chunker(Protocol):
    def chunk(self, document: CanonicalDocument, config: Mapping[str, Any]) -> tuple[ChunkDraft, ...]: ...


@runtime_checkable
class ChunkMetadataEnricher(Protocol):
    def enrich(self, chunk: ChunkDraft, document_metadata: Mapping[str, Any]) -> ChunkDraft: ...


@runtime_checkable
class PreProcessor(Protocol):
    def process(
        self, context: QueryContext, scope: ResolvedScope, plan: RetrievalPlan | None = None
    ) -> RetrievalPlan: ...


@runtime_checkable
class Retriever(Protocol):
    def retrieve(self, plan: RetrievalPlan) -> Sequence[EvidenceCandidate]: ...


@runtime_checkable
class PostProcessor(Protocol):
    stages: tuple[str, ...]
    def process(self, candidates: Sequence[EvidenceCandidate], plan: RetrievalPlan) -> EvidenceSet: ...


@runtime_checkable
class Generator(Protocol):
    def generate(self, *args, **kwargs) -> tuple[GenerationResult, tuple[Citation, ...]]: ...
