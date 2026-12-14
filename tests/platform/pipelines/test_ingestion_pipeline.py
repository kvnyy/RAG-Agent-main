from __future__ import annotations

import pytest

from backend.app.rag.contracts.base import ContractError
from backend.app.rag.contracts.documents import DocumentBlock, ParsedDocument, RawDocument, SourceReference
from backend.app.rag.ingestion.metadata.default import DefaultMetadataExtractor
from backend.app.rag.ingestion.normalizers.default import DefaultDocumentNormalizer
from backend.app.rag.ingestion.parsers.registry import ParserRegistry
from backend.app.rag.ingestion.pipeline import IngestionPipeline


class Reader:
    def read(self, source):
        return RawDocument(source, source.metadata["filename"], source.metadata["mime_type"], source.metadata["data"])


class GoldenParser:
    def parse(self, raw):
        if raw.data == b"empty":
            raise ContractError("empty parse", code="empty_parse")
        if raw.data == b"timeout":
            raise TimeoutError("parser timeout")
        return ParsedDocument("golden", "1", (DocumentBlock(0, raw.data.decode(), page=1),), {"format": raw.filename})


def source(filename="a.txt", data=b"hello"):
    mime = "text/plain" if filename.endswith((".txt", ".md")) else "application/octet-stream"
    return SourceReference("memory://doc", "key", {"filename": filename, "mime_type": mime, "data": data})


def pipeline():
    parsers = ParserRegistry()
    parsers.register(GoldenParser(), extensions={".pdf", ".docx", ".md", ".html", ".csv", ".xlsx", ".txt"})
    return IngestionPipeline(Reader(), parsers, DefaultMetadataExtractor(), DefaultDocumentNormalizer())


@pytest.mark.parametrize("filename", ["a.pdf", "a.docx", "a.md", "a.html", "a.csv", "a.xlsx"])
def test_golden_formats_produce_canonical_document_without_indexing(filename):
    result = pipeline().run(source(filename), "ver-1")
    assert result.canonical.document_version_id == "ver-1"
    assert result.canonical.text == "hello"
    assert result.canonical.metadata["format"] == filename
    assert not hasattr(result.canonical, "chunks")


def test_ingestion_failures_and_explicit_metadata_fallback():
    with pytest.raises(ContractError, match="Unsupported"):
        pipeline().run(source("a.exe"), "ver")
    with pytest.raises(ContractError, match="empty"):
        pipeline().run(source(data=b"empty"), "ver")
    with pytest.raises(TimeoutError):
        pipeline().run(source(data=b"timeout"), "ver")

    class BrokenEnhancer:
        def extract(self, raw, parsed):
            raise RuntimeError("metadata unavailable")
    parsers = ParserRegistry()
    parsers.register(GoldenParser(), extensions={".txt"})
    tolerant = IngestionPipeline(Reader(), parsers, BrokenEnhancer(), DefaultDocumentNormalizer())
    result = tolerant.run(source(), "ver", metadata_config={"allow_fallback": True})
    assert result.metadata["metadata_fallback"] is True
