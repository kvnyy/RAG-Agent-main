from __future__ import annotations

import pytest

from backend.app.rag.contracts.base import ContractError
from backend.app.rag.contracts.generation import GenerationResult, PromptRequest
from backend.app.rag.contracts.retrieval import EvidenceSet


class FakeChatModel:
    model_id = "fake-chat"
    capabilities = frozenset({"stream", "usage", "cancellation"})
    def generate(self, request: PromptRequest):
        from backend.app.rag.contracts.generation import RawGeneration
        return RawGeneration("answer", self.model_id, {"total_tokens": 3})
    def generate_stream(self, request: PromptRequest, cancel=None):
        yield "ans"
        yield "wer"


def test_chat_model_port_supports_sync_stream_usage_and_cancellation_capability():
    model = FakeChatModel()
    result = model.generate(PromptRequest("system", "question"))
    assert result.usage["total_tokens"] == 3
    assert "".join(model.generate_stream(PromptRequest("system", "question"))) == "answer"
    assert "cancellation" in model.capabilities


def test_direct_result_has_no_evidence_or_citations():
    result = GenerationResult("direct")
    result.validate_against(EvidenceSet())
    assert result.used_evidence_ids == ()
    with pytest.raises(ContractError):
        GenerationResult("bad", ("unknown",)).validate_against(EvidenceSet())
