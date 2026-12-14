from __future__ import annotations

import re
from dataclasses import dataclass, field
from typing import Any, Mapping

from .base import SCHEMA_VERSION, ContractError, require_schema_version, stable_hash
from .documents import DocumentBlock

_HASH = re.compile(r"^[0-9a-f]{64}$")


@dataclass(frozen=True, slots=True)
class IndexInput:
    document_version_ids: tuple[str, ...]
    canonical_hashes: Mapping[str, str]
    profile: Mapping[str, Any]
    input_hash: str
    schema_version: str = SCHEMA_VERSION

    def __post_init__(self) -> None:
        require_schema_version(self.schema_version)
        if not self.document_version_ids:
            raise ContractError("IndexInput requires document versions")
        if len(set(self.document_version_ids)) != len(self.document_version_ids):
            raise ContractError("IndexInput document versions must be unique")
        if set(self.document_version_ids) != set(self.canonical_hashes):
            raise ContractError("IndexInput Canonical hashes must match document versions")
        for version_id, value in self.canonical_hashes.items():
            if not _HASH.fullmatch(value):
                raise ContractError(f"Canonical hash for {version_id} must be a SHA-256 hex digest")
        if not _HASH.fullmatch(self.input_hash):
            raise ContractError("IndexInput input_hash must be a SHA-256 hex digest")

    @classmethod
    def create(
        cls,
        document_version_ids: tuple[str, ...] | list[str],
        canonical_hashes: Mapping[str, str],
        profile: Mapping[str, Any],
    ) -> "IndexInput":
        ordered = tuple(dict.fromkeys(document_version_ids))
        normalized_hashes = {key: canonical_hashes.get(key, "") for key in ordered}
        input_hash = stable_hash({
            "document_version_ids": ordered,
            "canonical_hashes": normalized_hashes,
            "profile": dict(profile),
            "schema_version": SCHEMA_VERSION,
        })
        return cls(ordered, normalized_hashes, dict(profile), input_hash)


@dataclass(frozen=True, slots=True)
class ChunkDraft:
    document_version_id: str
    ordinal: int
    text: str
    chunk_hash: str
    page: int | None = None
    section: str = ""
    metadata: Mapping[str, Any] = field(default_factory=dict)
    source_location: Mapping[str, Any] = field(default_factory=dict)

    @classmethod
    def create(
        cls,
        document_version_id: str,
        ordinal: int,
        text: str,
        *,
        page: int | None = None,
        section: str = "",
        metadata: Mapping[str, Any] | None = None,
        source_location: Mapping[str, Any] | None = None,
    ) -> "ChunkDraft":
        if not text.strip():
            raise ContractError("Chunk text cannot be empty")
        chunk_hash = stable_hash({
            "document_version_id": document_version_id, "ordinal": ordinal, "text": text,
            "page": page, "section": section, "source_location": dict(source_location or {}),
        })
        return cls(document_version_id, ordinal, text, chunk_hash, page, section, dict(metadata or {}), dict(source_location or {}))

    @classmethod
    def from_block(cls, document_version_id: str, block: DocumentBlock) -> "ChunkDraft":
        return cls.create(
            document_version_id, block.ordinal, block.text, page=block.page, section=block.section,
            metadata=block.metadata, source_location=block.source_location,
        )


@dataclass(frozen=True, slots=True)
class IndexChunk:
    id: str
    index_version_id: str
    draft: ChunkDraft
    chunk_set_id: str | None = None


@dataclass(frozen=True, slots=True)
class ArtifactHandle:
    kind: str
    namespace: str
    count: int
    model: str = ""
    dimensions: int | None = None
    metadata: Mapping[str, Any] = field(default_factory=dict)


@dataclass(frozen=True, slots=True)
class Manifest:
    index_version_id: str
    index_input: IndexInput
    chunk_ids: tuple[str, ...]
    chunk_hashes: Mapping[str, str]
    artifacts: tuple[ArtifactHandle, ...]
    config_hash: str
    schema_version: str = SCHEMA_VERSION

    def __post_init__(self) -> None:
        require_schema_version(self.schema_version)
        if set(self.chunk_ids) != set(self.chunk_hashes):
            raise ContractError("Manifest chunk IDs and hashes differ")
        if len(set(self.chunk_ids)) != len(self.chunk_ids):
            raise ContractError("Manifest chunk IDs must be unique")

    def validate(self) -> None:
        if not self.chunk_ids:
            raise ContractError("Manifest cannot be READY without chunks")
        for artifact in self.artifacts:
            if artifact.count != len(self.chunk_ids):
                raise ContractError(
                    f"Manifest {artifact.kind} count {artifact.count} != chunk count {len(self.chunk_ids)}"
                )
            if artifact.kind == "vector" and (artifact.dimensions is None or artifact.dimensions <= 0):
                raise ContractError("Manifest vector dimensions must be positive")
