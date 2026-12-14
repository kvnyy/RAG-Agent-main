from __future__ import annotations

import pytest

from backend.app.rag.contracts.base import ContractError
from backend.app.rag.contracts.documents import CanonicalDocument, DocumentBlock
from backend.app.rag.contracts.indexing import IndexInput
from backend.app.rag.indexing.chunkers.legacy import LegacyChunker
from backend.app.rag.indexing.enrichers.default import DefaultChunkMetadataEnricher
from backend.app.rag.indexing.manifests.builder import ManifestBuilder
from backend.app.rag.indexing.pipeline import IndexingPipeline


def document(version="ver", text="第一段内容。" * 30):
    return CanonicalDocument.create(
        document_version_id=version, blocks=(DocumentBlock(0, text, page=1),),
        metadata={"workspace_id": "ws", "kb_id": "kb", "document_id": "doc"}, parser_name="fake", parser_version="1",
    )


def test_frozen_input_and_pipeline_manifest():
    doc = document()
    frozen = IndexInput.create((doc.document_version_id,), {doc.document_version_id: doc.canonical_hash}, {"chunk_size": 40, "chunk_overlap": 5})
    profile = {"chunk_size": 40, "chunk_overlap": 5}
    frozen_with_profile = IndexInput.create((doc.document_version_id,), {doc.document_version_id: doc.canonical_hash}, profile)
    profile["chunk_size"] = 999
    assert frozen_with_profile.profile["chunk_size"] == 40

    class Writer:
        def write(self, index_version_id, chunks, documents):
            from backend.app.rag.contracts.indexing import ArtifactHandle, IndexChunk
            indexed = tuple(IndexChunk(f"{index_version_id}:{item.document_version_id}:{item.ordinal}", index_version_id, item) for item in chunks)
            return indexed, (ArtifactHandle("vector", index_version_id, len(chunks), model="fake", dimensions=2), ArtifactHandle("lexical", index_version_id, len(chunks)))
    result = IndexingPipeline(LegacyChunker(), DefaultChunkMetadataEnricher(), Writer(), ManifestBuilder()).run("idx", frozen, (doc,))
    assert result.manifest.chunk_ids
    assert all(chunk.index_version_id == "idx" for chunk in result.chunks)
    result.manifest.validate()


def test_pipeline_rejects_input_drift_and_bad_artifacts():
    doc = document()
    frozen = IndexInput.create((doc.document_version_id,), {doc.document_version_id: doc.canonical_hash}, {})
    with pytest.raises(ContractError, match="Canonical"):
        IndexingPipeline(LegacyChunker(), DefaultChunkMetadataEnricher(), None, ManifestBuilder()).run("idx", frozen, (document(text="changed"),))

    class BadWriter:
        def write(self, index_version_id, chunks, documents):
            from backend.app.rag.contracts.indexing import ArtifactHandle, IndexChunk
            return tuple(IndexChunk(str(i), index_version_id, item) for i, item in enumerate(chunks)), (ArtifactHandle("vector", index_version_id, 999, dimensions=2),)
    with pytest.raises(ContractError, match="count"):
        IndexingPipeline(LegacyChunker(), DefaultChunkMetadataEnricher(), BadWriter(), ManifestBuilder()).run("idx", frozen, (doc,))
