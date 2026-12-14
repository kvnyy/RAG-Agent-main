from __future__ import annotations

from dataclasses import dataclass
from typing import Any, Mapping

from ...domain.models import RagState
from ..contracts.retrieval import QueryContext, ResolvedScope


@dataclass(frozen=True, slots=True)
class WorkflowExecution:
    """Immutable execution input shared by every workflow implementation."""

    state: RagState
    definition: Mapping[str, Any]
    resolved_scope: ResolvedScope
    chat_model: Any


class PipelineBuilder:
    """Build common pipeline inputs; scope authorization is supplied by Application."""

    def __init__(self, scope_resolver, retrieval_pipeline, generation_pipeline, model_port_resolver):
        self.scope_resolver = scope_resolver
        self.retrieval_pipeline = retrieval_pipeline
        self.generation_pipeline = generation_pipeline
        self.model_port_resolver = model_port_resolver

    def resolve_scope(self, state: RagState) -> ResolvedScope:
        resolved = state.config_snapshot.get("_resolved_scope")
        if resolved is not None:
            if not isinstance(resolved, ResolvedScope):
                raise TypeError("Resolved scope must use the shared contract")
            return resolved
        if self.scope_resolver is None:
            raise ValueError("No Application scope resolver configured")
        return self.scope_resolver(state)

    def resolve_model(self, profile):
        if self.model_port_resolver is None:
            raise ValueError("No chat model port resolver configured")
        model = self.model_port_resolver(profile)
        if not hasattr(model, "generate") or not hasattr(model, "capabilities"):
            raise ValueError("Chat model does not satisfy ChatModelPort capabilities")
        return model

    @staticmethod
    def query(state: RagState, *, top_k: int, candidate_limit: int) -> QueryContext:
        request = state.request
        return QueryContext(
            question=request.question,
            workspace_id=request.workspace_id,
            user_id=request.user_id,
            knowledge_base_ids=tuple(request.scope.all_kb_ids()),
            document_ids=tuple(request.scope.document_ids),
            tags=tuple(request.scope.tags),
            history=tuple(request.history),
            budgets={"top_k": top_k, "candidate_limit": candidate_limit},
        )

    def retrieve(self, state: RagState, scope: ResolvedScope, *, top_k: int, candidate_limit: int):
        if self.retrieval_pipeline is None:
            raise ValueError("RetrievalPipeline is not configured")
        query = self.query(state, top_k=top_k, candidate_limit=candidate_limit)
        # RetrievalPipeline owns preprocessing and postprocessing; do not repeat either here.
        return self.retrieval_pipeline.run(query, scope)

    def generate(self, state: RagState, evidence, model, *, prompt_config, token_budget: int):
        if self.generation_pipeline is None:
            raise ValueError("GenerationPipeline is not configured")
        # GenerationPipeline owns context, prompting, parsing and citation validation exactly once.
        return self.generation_pipeline.run(
            state.request.question,
            state.request.history,
            evidence,
            model,
            prompt_config=prompt_config,
            token_budget=token_budget,
        )


class WorkflowCatalog:
    """Registered workflow definitions with an optional explicit legacy compatibility adapter."""

    def __init__(self, legacy=None):
        self._workflows: dict[str, Any] = {}
        self.legacy = legacy

    def register(self, name: str, workflow, *, replace: bool = False) -> None:
        if not name or name in self._workflows and not replace:
            raise ValueError(f"Workflow is empty or already registered: {name}")
        self._workflows[name] = workflow

    def get(self, name: str):
        if name in self._workflows:
            return self._workflows[name]
        if self.legacy is not None and self.legacy.supports(name):
            return self.legacy
        raise ValueError(f"Unknown workflow: {name}")

    def validate(self, definition: Mapping[str, Any]) -> None:
        name = str(definition.get("workflow_name", ""))
        workflow = self.get(name)
        validate = getattr(workflow, "validate", None)
        if validate is not None:
            validate(definition)


class WorkflowRuntime:
    """Select a workflow and provide one resolved scope, model port and config snapshot."""

    def __init__(self, catalog: WorkflowCatalog, pipelines: PipelineBuilder):
        self.catalog = catalog
        self.pipelines = pipelines

    def run(self, definition: dict[str, Any], state: RagState, model_profile=None) -> RagState:
        self.catalog.validate(definition)
        name = str(definition.get("workflow_name", ""))
        workflow = self.catalog.get(name)
        execution = WorkflowExecution(
            state=state,
            definition=definition,
            resolved_scope=self.pipelines.resolve_scope(state),
            chat_model=self.pipelines.resolve_model(model_profile),
        )
        return workflow.execute(definition, state, execution)
