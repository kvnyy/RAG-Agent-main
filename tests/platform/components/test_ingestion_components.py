from __future__ import annotations

import pytest

from backend.app.infrastructure.parsing import DocumentParserAdapter
from backend.app.rag.contracts.base import ContractError
from backend.app.rag.contracts.documents import DocumentBlock, ParsedDocument, RawDocument, SourceReference


def raw(filename="a.txt", data=b"hello world"):
    return RawDocument(SourceReference("memory://a", "a.txt"), filename, "text/plain", data)


def test_document_parser_adapter_returns_ordered_blocks():
    parsed = DocumentParserAdapter().parse(raw())
    assert isinstance(parsed, ParsedDocument)
    assert parsed.text == "hello world"
    assert parsed.blocks[0].ordinal == 0
    assert parsed.parser_name == "legacy-document-parser"


def test_parser_rejects_unknown_and_empty_content():
    parser = DocumentParserAdapter()
    with pytest.raises(ContractError, match="empty|Unsupported"):
        parser.parse(raw(data=b""))
    with pytest.raises(ContractError, match="Unsupported"):
        parser.parse(raw(filename="a.exe"))


def test_metadata_and_normalizer_ports_accept_fakes():
    class Metadata:
        def extract(self, raw_document, parsed):
            return {"title": raw_document.filename, "parser": parsed.parser_name}

    class Normalizer:
        def normalize(self, parsed, metadata, document_version_id):
            from backend.app.rag.contracts.documents import CanonicalDocument
            return CanonicalDocument.create(
                document_version_id=document_version_id, blocks=parsed.blocks,
                metadata=metadata, parser_name=parsed.parser_name, parser_version=parsed.parser_version,
            )

    parsed = ParsedDocument("fake", "1", (DocumentBlock(0, "text"),))
    metadata = Metadata().extract(raw(), parsed)
    canonical = Normalizer().normalize(parsed, metadata, "ver")
    assert canonical.metadata["title"] == "a.txt"
    assert canonical.document_version_id == "ver"
