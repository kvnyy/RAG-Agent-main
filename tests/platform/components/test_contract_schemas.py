from __future__ import annotations

from dataclasses import FrozenInstanceError

import pytest

from backend.app.rag.contracts.base import ContractError, TraceRecorder
from backend.app.rag.contracts.documents import CanonicalDocument, DocumentBlock, RawDocument, SourceReference
from backend.app.rag.contracts.generation import Citation, GenerationResult
from backend.app.rag.contracts.indexing import IndexInput
from backend.app.rag.contracts.retrieval import EvidenceCandidate, EvidenceSet, ResolvedScope


def raw_document(schema_version: str = "1.0") -> RawDocument:
    return RawDocument(
        source=SourceReference(uri="memory://doc", storage_key="ws/doc/original.txt"),
        filename="doc.txt",
        mime_type="text/plain",
        data=b"hello",
        schema_version=schema_version,
    )


def test_schema_version_is_validated_at_the_boundary():
    with pytest.raises(ContractError, match="schema_version"):
        raw_document("2.0")


def test_canonical_document_has_structure_and_no_index_state():
    document = CanonicalDocument.create(
        document_version_id="ver-1",
        blocks=(DocumentBlock(ordinal=0, text="hello", page=1),),
        metadata={"title": "Doc"},
        parser_name="fake",
        parser_version="1",
    )
    assert document.canonical_hash
    assert document.text == "hello"
    assert not hasattr(document, "embedding")
    assert not hasattr(document, "score")


def test_index_input_is_ordered_deduplicated_frozen_and_hashed():
    index_input = IndexInput.create(
        document_version_ids=("ver-1", "ver-1", "ver-2"),
        canonical_hashes={"ver-1": "a" * 64, "ver-2": "b" * 64},
        profile={"chunk_size": 100},
    )
    assert index_input.document_version_ids == ("ver-1", "ver-2")
    assert len(index_input.input_hash) == 64
    with pytest.raises(FrozenInstanceError):
        index_input.input_hash = "changed"
    with pytest.raises(ContractError, match="Canonical hash"):
        IndexInput.create(("ver-1",), {"ver-1": "bad"}, {})


def test_evidence_and_generation_keep_actual_id_relationships():
    scope = ResolvedScope(
        workspace_id="ws", user_id="u", index_version_ids=("idx",), document_version_ids=("ver",)
    )
    assert scope.index_filter().index_version_ids == ("idx",)
    candidate = EvidenceCandidate(
        evidence_id="ev", chunk_id="chk", document_id="doc", document_version_id="ver",
        index_version_id="idx", text="hello", retriever="fake", raw_score=1.0,
    )
    evidence = EvidenceSet(candidates=(candidate,))
    result = GenerationResult(answer="hello [ev]", used_evidence_ids=("ev",))
    result.validate_against(evidence)
    citation = Citation(evidence_id="ev", chunk_id="chk", document_id="doc", document_version_id="ver")
    assert citation.evidence_id in result.used_evidence_ids
    invalid = GenerationResult(answer="bad", used_evidence_ids=("other",))
    with pytest.raises(ContractError, match="unknown evidence"):
        invalid.validate_against(evidence)


def test_trace_redacts_secrets_and_nested_sensitive_content():
    recorder = TraceRecorder()
    record = recorder.record(
        kind="parser", name="fake", version="1", config={"api_key": "secret", "safe": 1},
        metadata={"prompt": "private", "nested": {"token": "secret", "count": 2}},
    )
    assert record["config"]["api_key"] == "[redacted]"
    assert record["metadata"]["prompt"] == "[redacted]"
    assert record["metadata"]["nested"]["token"] == "[redacted]"
    assert record["metadata"]["nested"]["count"] == 2
