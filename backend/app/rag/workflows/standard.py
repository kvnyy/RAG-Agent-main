from __future__ import annotations

from typing import Any, Mapping

from ...domain.models import Citation as DomainCitation
from ...domain.models import Evidence, RagState
from .runtime import WorkflowExecution


class StandardWorkflow:
    """Standard is exactly one RetrievalPipeline followed by one GenerationPipeline."""

    def __init__(self, pipelines):
        self.pipelines = pipelines

    @staticmethod
    def validate(definition: Mapping[str, Any]) -> None:
        required = {
            "retrieval.hybrid", "ranking.rerank", "context.assemble",
            "generation.answer", "validation.citation",
        }
        stages = {item.get("type") for item in definition.get("stages", [])}
        missing = required - stages
        if missing:
            raise ValueError(f"Standard workflow is missing stages: {sorted(missing)}")

    @staticmethod
    def _stage(definition: Mapping[str, Any], stage_type: str) -> dict[str, Any]:
        return next((dict(item.get("config", {})) for item in definition.get("stages", []) if item.get("type") == stage_type), {})

    def execute(self, definition, state: RagState, execution: WorkflowExecution) -> RagState:
        retrieval = self._stage(definition, "retrieval.hybrid")
        ranking = self._stage(definition, "ranking.rerank")
        context = self._stage(definition, "context.assemble")
        generation = self._stage(definition, "generation.answer")
        if state.event_sink:
            state.event_sink("stage.started", {"stage": "retrieval.pipeline", "status": "started"})
        evidence_set = self.pipelines.retrieve(
            state,
            execution.resolved_scope,
            top_k=int(ranking.get("top_k", 8)),
            candidate_limit=int(retrieval.get("candidate_k", 30)),
        )
        if state.event_sink:
            state.event_sink("retrieval.completed", {
                "stage": "retrieval.pipeline", "candidates": len(evidence_set.candidates),
                "index_versions": list(execution.resolved_scope.index_version_ids),
            })
            state.event_sink("stage.completed", {"stage": "retrieval.pipeline", "status": "completed"})
        output = self.pipelines.generate(
            state,
            evidence_set,
            execution.chat_model,
            prompt_config=generation,
            token_budget=int(context.get("max_context_tokens", state.request.max_context_tokens)),
        )
        state.evidence = [
            Evidence(
                chunk_id=item.chunk_id, document_id=item.document_id,
                document_version_id=item.document_version_id, document_name=item.document_name,
                text=item.text, score=item.normalized_score, page=item.page,
                section=item.section, metadata={**dict(item.metadata), "evidence_id": item.evidence_id},
            )
            for item in evidence_set.candidates
        ]
        state.context = output.context.rendered_context
        state.answer = output.result.answer
        state.citations = [
            DomainCitation(
                index=item.index, chunk_id=item.chunk_id, document_id=item.document_id,
                document_version_id=item.document_version_id, document_name=item.document_name,
                page=item.page, section=item.section, quote=item.quote, score=item.score,
            )
            for item in output.citations
        ]
        state.retrieval_rounds = 1
        state.answer_streamed = bool(output.result.streamed)
        state.trace.extend(dict(item) for item in evidence_set.trace)
        state.trace.extend(dict(item) for item in output.trace)
        return state
