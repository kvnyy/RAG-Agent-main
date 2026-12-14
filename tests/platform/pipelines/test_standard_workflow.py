from __future__ import annotations

from dataclasses import replace

import pytest

from backend.app.domain.models import RagRequest, RagState, RunScope
from backend.app.rag.contracts.generation import GenerationContext, GenerationResult
from backend.app.rag.contracts.retrieval import EvidenceCandidate, EvidenceSet, ResolvedScope
from backend.app.rag.generation.pipeline import GenerationOutput
from backend.app.rag.workflows.runtime import PipelineBuilder, WorkflowCatalog, WorkflowRuntime
from backend.app.rag.workflows.standard import StandardWorkflow


def scope():
    return ResolvedScope(
        workspace_id="w", user_id="u", index_version_ids=("idx",),
        document_version_ids=("v1",), knowledge_base_ids=("kb",),
    )


def candidate():
    return EvidenceCandidate(
        evidence_id="c1", chunk_id="c1", document_id="d1", document_version_id="v1",
        index_version_id="idx", text="保修期为两年", retriever="dense", raw_score=0.9,
        normalized_score=0.9, document_name="manual.txt",
    )


def state():
    return RagState(
        request=RagRequest(
            workspace_id="w", user_id="u", question="保修多久？",
            scope=RunScope(knowledge_base_ids=["kb"]),
        ),
        config_snapshot={"_resolved_scope": scope()},
    )


class CountingRetrieval:
    def __init__(self):
        self.calls = 0

    def run(self, query, resolved):
        self.calls += 1
        assert resolved == scope()
        return EvidenceSet((candidate(),), ({"stage": "retrieve"},))


class CountingGeneration:
    def __init__(self):
        self.calls = 0

    def run(self, question, history, evidence, model, **kwargs):
        self.calls += 1
        context = GenerationContext(
            question=question, history=tuple(history), rendered_context=evidence.candidates[0].text,
            context_evidence_ids=("c1",), token_count=4,
        )
        result = GenerationResult(answer="两年 [c1]", used_evidence_ids=("c1",))
        citation = replace(
            __import__("backend.app.rag.contracts.generation", fromlist=["Citation"]).Citation(
                evidence_id="c1", chunk_id="c1", document_id="d1", document_version_id="v1",
                index=1, document_name="manual.txt", page=None, section="", quote="保修期为两年", score=0.9,
            )
        )
        return GenerationOutput(result, (citation,), context, ({"stage": "generation"},))


class FakeModel:
    model_id = "fake"
    capabilities = frozenset()

    def generate(self, _request):
        raise AssertionError("the counting generation pipeline owns model invocation")


def definition():
    return {
        "workflow_name": "standard_v1",
        "stages": [
            {"type": "query.rewrite", "config": {}},
            {"type": "retrieval.hybrid", "config": {"candidate_k": 30}},
            {"type": "ranking.rerank", "config": {"top_k": 8}},
            {"type": "context.assemble", "config": {"max_context_tokens": 6000}},
            {"type": "generation.answer", "config": {"max_tokens": 1000}},
            {"type": "validation.citation", "config": {}},
        ],
    }


def test_standard_workflow_runs_each_common_pipeline_exactly_once():
    retrieval = CountingRetrieval()
    generation = CountingGeneration()
    builder = PipelineBuilder(None, retrieval, generation, lambda _profile: FakeModel())
    catalog = WorkflowCatalog()
    catalog.register("standard_v1", StandardWorkflow(builder))
    runtime = WorkflowRuntime(catalog, builder)

    result = runtime.run(definition(), state(), None)

    assert retrieval.calls == 1
    assert generation.calls == 1
    assert result.answer == "两年 [c1]"
    assert result.retrieval_rounds == 1
    assert [item.chunk_id for item in result.citations] == ["c1"]
    assert [item["stage"] for item in result.trace] == ["retrieve", "generation"]


def test_standard_catalog_rejects_unknown_workflow_without_legacy_fallback():
    catalog = WorkflowCatalog()
    catalog.register("standard_v1", StandardWorkflow(PipelineBuilder(None, None, None, None)))
    try:
        catalog.get("missing")
    except ValueError as exc:
        assert "Unknown workflow" in str(exc)
    else:
        raise AssertionError("unknown workflow must fail explicitly")

def test_workflow_presets_are_immutable_and_do_not_enable_optional_retrievers():
    from backend.app.application.configuration import WORKFLOW_PRESETS, workflow_preset
    assert set(WORKFLOW_PRESETS) == {"fast", "normal", "ultra", "deep"}
    snapshot = workflow_preset("deep")
    assert snapshot.config["workflow_name"] == "adaptive_rag_domain_v1"
    assert snapshot.config["stages"][0]["config"]["tree"]["n_iters"] == 6
    with pytest.raises(TypeError):
        snapshot.config["workflow_name"] = "changed"
    text = repr(snapshot.config).lower()
    assert "small-to-big" not in text
    assert "elasticsearch" not in text
    assert "plan-and-solve" not in text
