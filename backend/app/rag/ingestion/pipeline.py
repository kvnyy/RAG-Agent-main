from __future__ import annotations

from dataclasses import dataclass
from typing import Any, Mapping

from ..contracts.base import TraceRecorder
from ..contracts.documents import CanonicalDocument, SourceReference


@dataclass(frozen=True, slots=True)
class IngestionResult:
    canonical: CanonicalDocument
    metadata: Mapping[str, Any]
    warnings: tuple[str, ...]
    trace: tuple[Mapping[str, Any], ...]


class IngestionPipeline:
    def __init__(self, reader, parsers, metadata_extractor, normalizer):
        self.reader = reader
        self.parsers = parsers
        self.metadata_extractor = metadata_extractor
        self.normalizer = normalizer
        self.tracer = TraceRecorder()

    def run(
        self,
        source: SourceReference,
        document_version_id: str,
        *,
        parser_name: str = "",
        metadata_config: Mapping[str, Any] | None = None,
    ) -> IngestionResult:
        config = dict(metadata_config or {})
        raw = self.reader.read(source)
        parsed = self.parsers.parse(raw, parser_name)
        try:
            metadata = dict(self.metadata_extractor.extract(raw, parsed))
        except Exception:
            if not config.get("allow_fallback", False):
                raise
            metadata = {
                "filename": raw.filename, "mime_type": raw.mime_type, **dict(parsed.metadata),
                "metadata_fallback": True,
            }
        canonical = self.normalizer.normalize(parsed, metadata, document_version_id)
        trace = self.tracer.record(
            kind="pipeline", name="ingestion", version="1.0", config={"parser": parser_name or "auto"},
            input_count=1, output_count=len(canonical.blocks),
            fallback="metadata" if metadata.get("metadata_fallback") else "",
            metadata={"document_version_id": document_version_id, "warnings": list(canonical.warnings)},
        )
        return IngestionResult(canonical, metadata, canonical.warnings, (trace,))
