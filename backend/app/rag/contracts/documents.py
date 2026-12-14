from __future__ import annotations

from dataclasses import dataclass, field
from typing import Any, Mapping

from .base import SCHEMA_VERSION, ContractError, require_schema_version, stable_hash


@dataclass(frozen=True, slots=True)
class SourceReference:
    uri: str
    storage_key: str = ""
    metadata: Mapping[str, Any] = field(default_factory=dict)

    def __post_init__(self) -> None:
        if not self.uri and not self.storage_key:
            raise ContractError("SourceReference requires a URI or storage key")


@dataclass(frozen=True, slots=True)
class RawDocument:
    source: SourceReference
    filename: str
    mime_type: str
    data: bytes
    source_metadata: Mapping[str, Any] = field(default_factory=dict)
    schema_version: str = SCHEMA_VERSION

    def __post_init__(self) -> None:
        require_schema_version(self.schema_version)
        if not self.filename:
            raise ContractError("RawDocument filename is required")
        if not isinstance(self.data, bytes):
            raise ContractError("RawDocument data must be bytes")

    @property
    def size_bytes(self) -> int:
        return len(self.data)


@dataclass(frozen=True, slots=True)
class DocumentBlock:
    ordinal: int
    text: str
    page: int | None = None
    section: str = ""
    kind: str = "text"
    source_location: Mapping[str, Any] = field(default_factory=dict)
    metadata: Mapping[str, Any] = field(default_factory=dict)

    def __post_init__(self) -> None:
        if self.ordinal < 0:
            raise ContractError("DocumentBlock ordinal must be non-negative")
        if self.page is not None and self.page < 1:
            raise ContractError("DocumentBlock page must be >= 1")


@dataclass(frozen=True, slots=True)
class ParsedDocument:
    parser_name: str
    parser_version: str
    blocks: tuple[DocumentBlock, ...]
    metadata: Mapping[str, Any] = field(default_factory=dict)
    warnings: tuple[str, ...] = ()
    schema_version: str = SCHEMA_VERSION

    def __post_init__(self) -> None:
        require_schema_version(self.schema_version)
        if not self.blocks:
            raise ContractError("ParsedDocument must contain at least one block", code="empty_parse")
        if [block.ordinal for block in self.blocks] != list(range(len(self.blocks))):
            raise ContractError("DocumentBlock order must be stable and contiguous")

    @property
    def text(self) -> str:
        return "\n\n".join(block.text for block in self.blocks if block.text).strip()


@dataclass(frozen=True, slots=True)
class CanonicalDocument:
    document_version_id: str
    blocks: tuple[DocumentBlock, ...]
    text: str
    metadata: Mapping[str, Any]
    canonical_hash: str
    parser_name: str = "unknown"
    parser_version: str = "unknown"
    warnings: tuple[str, ...] = ()
    schema_version: str = SCHEMA_VERSION

    def __post_init__(self) -> None:
        require_schema_version(self.schema_version)
        if not self.document_version_id:
            raise ContractError("CanonicalDocument document_version_id is required")
        if not self.text.strip():
            raise ContractError("CanonicalDocument text cannot be empty", code="empty_parse")
        if not self.canonical_hash:
            raise ContractError("CanonicalDocument canonical_hash is required")
        forbidden = {"chunks", "embeddings", "retrieval_score", "citations"} & set(self.metadata)
        if forbidden:
            raise ContractError(f"CanonicalDocument cannot contain index state: {sorted(forbidden)}")

    @classmethod
    def create(
        cls,
        *,
        document_version_id: str,
        blocks: tuple[DocumentBlock, ...],
        metadata: Mapping[str, Any] | None = None,
        parser_name: str = "unknown",
        parser_version: str = "unknown",
        warnings: tuple[str, ...] = (),
    ) -> "CanonicalDocument":
        text = "\n\n".join(block.text for block in blocks if block.text).strip()
        canonical_hash = stable_hash({
            "document_version_id": document_version_id,
            "text": text,
            "blocks": blocks,
            "metadata": dict(metadata or {}),
            "schema_version": SCHEMA_VERSION,
        })
        return cls(
            document_version_id=document_version_id,
            blocks=blocks,
            text=text,
            metadata=dict(metadata or {}),
            canonical_hash=canonical_hash,
            parser_name=parser_name,
            parser_version=parser_version,
            warnings=warnings,
        )
