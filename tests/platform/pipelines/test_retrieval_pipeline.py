from __future__ import annotations

from backend.app.rag.contracts.retrieval import (
    EvidenceCandidate,
    EvidenceSet,
    QueryContext,
    ResolvedScope,
    RetrievalPlan,
)
from backend.app.rag.retrieval.pipeline import RetrievalPipeline
from backend.app.rag.retrieval.postprocessors.pipeline import PostProcessorPipeline
from backend.app.rag.retrieval.preprocessors.default import DefaultPreProcessor


def candidate(evidence_id, retriever, score=1.0, text=None):
    return EvidenceCandidate(
        evidence_id=evidence_id, chunk_id=evidence_id, document_id="doc", document_version_id="ver",
        index_version_id="idx", text=text or f"text-{evidence_id}", retriever=retriever,
        raw_score=score, provenance={"rank": 1},
    )


class Retriever:
    def __init__(self, name, values): self.name, self.values, self.capabilities = name, values, frozenset()
    def retrieve(self, plan): return self.values


def scope(): return ResolvedScope("ws", "u", ("idx",), ("ver",))
def context(): return QueryContext("question", "ws", "u")


def test_controlled_postprocessing_deduplicates_and_limits_without_token_truncation():
    values = [candidate("a", "dense"), candidate("a", "lexical"), candidate("b", "dense"), candidate("c", "lexical")]
    post = PostProcessorPipeline(candidate_limit=2)
    result = post.process(values, RetrievalPlan("question", ("question",), "single", scope()))
    assert isinstance(result, EvidenceSet)
    assert len(result.candidates) == 2
    assert result.candidates[0].evidence_id == "a"
    assert [item["stage"] for item in result.trace] == ["fuse", "rank", "filter", "expand", "candidate_limit"]
    assert result.candidates[0].text == "text-a"


def test_pipeline_supports_empty_partial_timeout_and_no_duplicate_legacy_rrf():
    class Timeout:
        capabilities = frozenset()
        def retrieve(self, plan): raise TimeoutError("timeout")
    pipeline = RetrievalPipeline(DefaultPreProcessor(), (Retriever("dense", [candidate("a", "dense")]), Timeout()), PostProcessorPipeline(), allow_partial=True)
    result = pipeline.run(context(), scope())
    assert result.evidence_ids == ("a",)
    assert any(item.get("fallback") == "partial_retriever_timeout" for item in result.trace)

    class LegacyFused(Retriever):
        def __init__(self):
            super().__init__("legacy", [candidate("a", "legacy")])
            self.capabilities = frozenset({"rrf"})
    post = PostProcessorPipeline()
    fused = RetrievalPipeline(DefaultPreProcessor(), (LegacyFused(),), post).run(context(), scope())
    assert next(item for item in fused.trace if item["stage"] == "fuse")["skipped"] is True
