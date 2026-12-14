from __future__ import annotations

from backend.app.rag.contracts.retrieval import EvidenceCandidate, ResolvedScope, RetrievalPlan


def test_retriever_receives_scope_and_returns_standard_candidates():
    captured = []
    class Retriever:
        def retrieve(self, plan):
            captured.append(plan.scope.index_filter())
            return [EvidenceCandidate(
                evidence_id="ev", chunk_id="chk", document_id="doc", document_version_id="ver",
                index_version_id="idx", text="text", retriever="fake", raw_score=1.0,
                provenance={"scope_applied": True},
            )]
    scope = ResolvedScope("ws", "user", ("idx",), ("ver",))
    plan = RetrievalPlan("question", ("question",), "single", scope)
    result = Retriever().retrieve(plan)
    assert captured[0].document_version_ids == ("ver",)
    assert result[0].provenance["scope_applied"] is True
