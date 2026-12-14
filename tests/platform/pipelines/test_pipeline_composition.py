from __future__ import annotations

from backend.app.rag.contracts.documents import DocumentBlock, ParsedDocument, RawDocument, SourceReference
from backend.app.rag.contracts.generation import RawGeneration
from backend.app.rag.contracts.indexing import ArtifactHandle, IndexChunk, IndexInput
from backend.app.rag.contracts.retrieval import EvidenceSet, ResolvedScope
from backend.app.rag.generation.citations.validator import CitationValidator
from backend.app.rag.generation.context.default import DefaultContextBuilder
from backend.app.rag.generation.generators.default import AnswerGenerator, AnswerParser
from backend.app.rag.generation.pipeline import GenerationPipeline
from backend.app.rag.generation.prompts.default import DefaultPromptBuilder
from backend.app.rag.indexing.chunkers.legacy import LegacyChunker
from backend.app.rag.indexing.enrichers.default import DefaultChunkMetadataEnricher
from backend.app.rag.indexing.manifests.builder import ManifestBuilder
from backend.app.rag.indexing.pipeline import IndexingPipeline
from backend.app.rag.ingestion.metadata.default import DefaultMetadataExtractor
from backend.app.rag.ingestion.normalizers.default import DefaultDocumentNormalizer
from backend.app.rag.ingestion.parsers.registry import ParserRegistry
from backend.app.rag.ingestion.pipeline import IngestionPipeline


def test_fixed_input_pipeline_composition_and_scope_denial():
    class Reader:
        def read(self, source): return RawDocument(source, "a.txt", "text/plain", b"indexed answer")
    class Parser:
        def parse(self, raw): return ParsedDocument("fake", "1", (DocumentBlock(0, raw.data.decode()),))
    parsers = ParserRegistry()
    parsers.register(Parser(), extensions={".txt"})
    canonical = IngestionPipeline(Reader(), parsers, DefaultMetadataExtractor(), DefaultDocumentNormalizer()).run(
        SourceReference("memory://a", "a", {"filename": "a.txt", "mime_type": "text/plain"}), "ver"
    ).canonical
    frozen = IndexInput.create(("ver",), {"ver": canonical.canonical_hash}, {})
    class Writer:
        def write(self, index_version_id, chunks, documents):
            return tuple(IndexChunk(f"c{i}", index_version_id, chunk) for i, chunk in enumerate(chunks)), (
                ArtifactHandle("vector", index_version_id, len(chunks), dimensions=2),
                ArtifactHandle("lexical", index_version_id, len(chunks)),
            )
    indexed = IndexingPipeline(LegacyChunker(), DefaultChunkMetadataEnricher(), Writer(), ManifestBuilder()).run("idx", frozen, (canonical,))
    assert indexed.manifest.chunk_ids
    allowed = ResolvedScope("ws", "u", ("idx",), ("ver",))
    denied = ResolvedScope("ws", "other", ("idx",), ("other",))
    assert allowed.index_filter().document_version_ids == ("ver",)
    assert denied.index_filter().document_version_ids == ("other",)

    class Model:
        model_id = "fake"
        capabilities = frozenset()
        def generate(self, request): return RawGeneration("direct", self.model_id)
        def generate_stream(self, request, cancel=None): yield "direct"
    generation = GenerationPipeline(DefaultContextBuilder(), DefaultPromptBuilder(), AnswerGenerator(), AnswerParser(), CitationValidator())
    output = generation.run("question", (), EvidenceSet(), Model())
    assert output.result.answer == "direct" and output.citations == ()
