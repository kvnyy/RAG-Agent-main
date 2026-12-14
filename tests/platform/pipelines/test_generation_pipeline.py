from __future__ import annotations

import pytest

from backend.app.rag.contracts.base import ContractError
from backend.app.rag.contracts.generation import RawGeneration
from backend.app.rag.contracts.retrieval import EvidenceCandidate, EvidenceSet
from backend.app.rag.generation.citations.validator import CitationValidator
from backend.app.rag.generation.context.default import DefaultContextBuilder
from backend.app.rag.generation.generators.default import AnswerGenerator, AnswerParser
from backend.app.rag.generation.pipeline import GenerationPipeline
from backend.app.rag.generation.prompts.default import DefaultPromptBuilder


def evidence():
    return EvidenceSet(candidates=(
        EvidenceCandidate("e1", "c1", "d1", "v1", "idx", "first evidence", "fake", 1.0, document_name="a.txt"),
        EvidenceCandidate("e2", "c2", "d2", "v2", "idx", "second evidence", "fake", 0.8, document_name="b.txt"),
    ))


class Model:
    model_id = "fake"
    capabilities = frozenset({"stream", "cancellation"})
    def __init__(self, text="answer [1]"): self.text = text
    def generate(self, request): return RawGeneration(self.text, self.model_id, {"total_tokens": 4})
    def generate_stream(self, request, cancel=None):
        for char in self.text:
            if cancel and cancel():
                raise TimeoutError("cancelled")
            yield char
    def health(self): return True


def pipeline(model):
    return GenerationPipeline(DefaultContextBuilder(), DefaultPromptBuilder(), AnswerGenerator(), AnswerParser(), CitationValidator())


def test_context_budget_used_ids_and_citations():
    output = pipeline(Model()).run("question", (), evidence(), Model(), token_budget=20)
    assert output.context.context_evidence_ids == ("e1",)
    assert output.context.dropped_evidence_ids == ("e2",)
    assert output.result.used_evidence_ids == ("e1",)
    assert [item.evidence_id for item in output.citations] == ["e1"]
    assert output.result.model_usage["total_tokens"] == 4


def test_unknown_ids_direct_and_stream_cancellation():
    with pytest.raises(ContractError, match="unknown evidence"):
        pipeline(Model("answer [missing]")).run("question", (), evidence(), Model("answer [missing]"))
    direct = pipeline(Model("direct answer")).run("question", (), EvidenceSet(), Model("direct answer"))
    assert direct.citations == () and direct.result.used_evidence_ids == ()
    with pytest.raises(TimeoutError):
        pipeline(Model()).run("question", (), evidence(), Model(), stream=True, cancel=lambda: True)
