from __future__ import annotations

from dataclasses import dataclass
from typing import Mapping

from ..contracts.base import ContractError, TraceRecorder
from ..contracts.indexing import Manifest


@dataclass(frozen=True, slots=True)
class IndexingResult:
    chunks: tuple
    manifest: Manifest
    trace: tuple[Mapping, ...]


class IndexingPipeline:
    def __init__(self, chunker, enricher, writer, manifest_builder):
        self.chunker = chunker
        self.enricher = enricher
        self.writer = writer
        self.manifest_builder = manifest_builder
        self.tracer = TraceRecorder()

    def run(self, index_version_id: str, index_input, documents) -> IndexingResult:
        by_id = {document.document_version_id: document for document in documents}
        if set(by_id) != set(index_input.document_version_ids):
            raise ContractError("IndexInput document set differs from CanonicalDocument input")
        drafts = []
        for version_id in index_input.document_version_ids:
            document = by_id[version_id]
            if document.canonical_hash != index_input.canonical_hashes[version_id]:
                raise ContractError(f"Canonical hash drift for {version_id}")
            for chunk in self.chunker.chunk(document, index_input.profile):
                drafts.append(self.enricher.enrich(chunk, document.metadata))
        if not drafts:
            raise ContractError("No chunks produced for index")
        chunks, artifacts = self.writer.write(index_version_id, tuple(drafts), documents)
        manifest = self.manifest_builder.build(index_version_id, index_input, chunks, artifacts)
        trace = self.tracer.record(
            kind="pipeline", name="indexing", version="1.0", config=index_input.profile,
            input_count=len(documents), output_count=len(chunks),
            metadata={"index_version_id": index_version_id, "input_hash": index_input.input_hash},
        )
        return IndexingResult(tuple(chunks), manifest, (trace,))
