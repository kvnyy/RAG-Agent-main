from __future__ import annotations

from dataclasses import asdict
from typing import Any

from ..domain.errors import ConflictError, FencingError, NotFoundError, ValidationError
from ..domain.models import (
    ChatRun,
    DocumentStatus,
    RagRequest,
    RagState,
    Role,
    RunEvent,
    RunScope,
    WorkspaceContext,
    utc_now,
)
from ..domain.ports import JobDispatcherPort, RepositoryPort
from ..rag.workflows.runtime import WorkflowCatalog, WorkflowRuntime
from .common import EventWriter, new_id, require_role
from .configuration import _thaw, workflow_preset


class ChatService:
    def __init__(
        self,
        repository: RepositoryPort,
        dispatcher: JobDispatcherPort,
        workflow_runtime: WorkflowRuntime,
        events: EventWriter,
        workflow_catalog: WorkflowCatalog,
    ):
        self.repository = repository
        self.dispatcher = dispatcher
        self.workflow_runtime = workflow_runtime
        self.events = events
        self.workflow_catalog = workflow_catalog

    def create_run(
        self,
        context: WorkspaceContext,
        question: str,
        scope: RunScope,
        session_id: str | None = None,
        profile_overrides: dict[str, str] | None = None,
        max_context_tokens: int = 6000,
        workflow_definition: dict[str, Any] | None = None,
        run_metadata: dict[str, Any] | None = None,
    ) -> ChatRun:
        require_role(context, Role.VIEWER)
        if not question.strip():
            raise ValidationError("问题不能为空")
        kb_ids = scope.all_kb_ids()
        if not kb_ids:
            raise ValidationError("至少选择一个知识库或临时附件")
        available_ready_documents: set[str] = set()
        for kb_id in kb_ids:
            kb = self.repository.get_knowledge_base(kb_id, context.workspace_id)
            if kb is None:
                raise NotFoundError(f"知识库不存在: {kb_id}")
            if not kb.active_index_version_id:
                raise ConflictError(f"知识库尚未建立可用索引: {kb.name}")
            documents = self.repository.list_documents(kb_id, context.workspace_id)
            if not documents:
                raise ConflictError(f"知识库没有文档: {kb.name}")
            ready_ids = {item.id for item in documents if item.status == DocumentStatus.READY}
            available_ready_documents.update(ready_ids)
        if scope.document_ids and not set(scope.document_ids).issubset(available_ready_documents):
            raise ConflictError("选择的文档尚未完成解析或不属于当前问答范围")

        workflow = self._select_workflow(context.workspace_id, profile_overrides or {})
        retrieval = self.repository.get_first_active_profile(context.workspace_id, "retrieval")
        model_profile = self.repository.get_first_active_profile(context.workspace_id, "model")
        prompt_profile = self.repository.get_first_active_profile(context.workspace_id, "prompt")
        model_config = model_profile.config if model_profile else {}
        model_backend = str(model_config.get("backend", "extractive"))
        generation_mode = (
            "llm"
            if model_backend in {"openai", "deepseek", "openai_compatible"}
            else "local"
        )
        model_meta = {
            "profile_id": model_profile.id if model_profile else "",
            "profile_name": model_profile.name if model_profile else "默认模型",
            "backend": model_backend,
            "model_name": (
                str(model_config.get("model") or "知识模型")
                if generation_mode == "llm"
                else "本地知识引擎"
            ),
            "generation_mode": generation_mode,
        }
        preset_name = profile_overrides.get("preset", "") if profile_overrides else ""
        base_definition = workflow_definition or (
            _thaw(workflow_preset(preset_name).config) if preset_name else workflow.config
        )
        workflow_definition = self._apply_profile_defaults(
            base_definition,
            retrieval.config if retrieval else {},
            model_profile.config if model_profile else {},
            prompt_profile.config if prompt_profile else {},
            max_context_tokens,
        )
        self.workflow_catalog.validate(workflow_definition)
        snapshot = {
            "project": dict(run_metadata or {}),
            "workflow_id": workflow.id,
            "workflow_name": f"preset:{preset_name}" if preset_name else workflow.name,
            "workflow": workflow_definition,
            "retrieval_id": retrieval.id if retrieval else "",
            "model_profile_id": model_profile.id if model_profile else "",
            "prompt_profile_id": prompt_profile.id if prompt_profile else "",
            "model": model_meta,
            "max_context_tokens": max_context_tokens,
        }
        run = ChatRun(
            id=new_id("run"),
            workspace_id=context.workspace_id,
            session_id=session_id or new_id("session"),
            user_id=context.user_id,
            question=question.strip(),
            scope={**asdict(scope), "_config_snapshot": snapshot},
            status="queued",
            config_snapshot_id=workflow.id,
        )
        started = RunEvent(
            new_id("evt"), run.id, 1, "run.started",
            {
                "run_id": run.id, "session_id": run.session_id,
                "workflow": snapshot["workflow_name"], "scope": asdict(scope),
            },
        )
        payload = {"run_id": run.id, "workspace_id": context.workspace_id}
        event_id = new_id("out")
        self.repository.create_chat_run(run, started, event_id=event_id, payload=payload)
        self.dispatcher.submit(event_id, "chat_run", payload)
        self.repository.mark_outbox_done(event_id)
        return run

    def run(self, run_id: str, workspace_id: str, fencing_token: int | None = None) -> None:
        run = self.repository.get_chat_run(run_id, workspace_id)
        if run is None:
            raise NotFoundError("问答运行不存在")
        if run.status in {"succeeded", "failed", "cancelled"}:
            return
        run.status = "running"
        self.repository.save_chat_run(run)
        execution_started = utc_now()
        try:
            scope_data = dict(run.scope)
            snapshot = scope_data.pop("_config_snapshot", {})
            scope = RunScope(**scope_data)
            previous_runs = self.repository.list_session_runs(
                run.session_id,
                workspace_id,
                limit=6,
                user_id=run.user_id,
            )
            history = [
                {
                    "question": item.question[:1000],
                    "answer": item.answer[:2500],
                }
                for item in reversed(previous_runs)
                if item.id != run.id and item.answer
            ]
            request = RagRequest(
                workspace_id=workspace_id,
                user_id=run.user_id,
                question=run.question,
                scope=scope,
                session_id=run.session_id,
                history=history,
                max_context_tokens=int(snapshot.get("max_context_tokens", 6000)),
            )
            model_profile = (
                self.repository.get_config_profile(
                    snapshot.get("model_profile_id", ""),
                    workspace_id,
                )
                if snapshot.get("model_profile_id")
                else None
            )
            state = RagState(
                request=request,
                config_snapshot={**snapshot, "_model_profile": model_profile},
                event_sink=lambda event_type, data: self.events.emit(run.id, event_type, data),
            )
            workflow = snapshot.get("workflow", {})
            state = self.workflow_runtime.run(workflow, state, model_profile)
            completion_events = [
                RunEvent(new_id("evt"), run.id, 0, "citation", asdict(citation))
                for citation in state.citations
            ]
            answer = state.answer.strip() or "没有生成可用回答。"
            if not state.answer_streamed:
                for start in range(0, len(answer), 80):
                    completion_events.append(RunEvent(
                        new_id("evt"), run.id, 0, "answer.delta", {"delta": answer[start : start + 80]},
                    ))
            completion_events.append(RunEvent(
                new_id("evt"), run.id, 0, "answer.completed", {"answer": answer},
            ))
            run.answer = answer
            run.citations = [asdict(item) for item in state.citations]
            run.status = "succeeded"
            run.completed_at = utc_now()
            duration_ms = max(
                0, int((run.completed_at - execution_started).total_seconds() * 1000),
            )
            completion_events.append(RunEvent(
                new_id("evt"), run.id, 0, "run.completed",
                {
                    "status": "succeeded", "citations": len(state.citations),
                    "retrieval_rounds": state.retrieval_rounds, "duration_ms": duration_ms,
                    "generation_mode": snapshot.get("model", {}).get("generation_mode", "local"),
                    "model_name": snapshot.get("model", {}).get("model_name", "本地知识引擎"),
                    "model_backend": snapshot.get("model", {}).get("backend", "extractive"),
                },
            ))
            # Answer and all completion events share one conditional transaction.
            self.repository.complete_chat_run(run, completion_events, fencing_token=fencing_token)
        except FencingError:
            raise
        except Exception as exc:
            run.status = "failed"
            run.error = str(exc)
            run.completed_at = utc_now()
            self.repository.complete_chat_run(
                run,
                [RunEvent(new_id("evt"), run.id, 0, "error", {"message": str(exc)})],
                fencing_token=fencing_token,
            )
            raise

    def get_run(self, context: WorkspaceContext, run_id: str) -> ChatRun:
        run = self.repository.get_chat_run(run_id, context.workspace_id)
        if run is None:
            raise NotFoundError("问答运行不存在")
        return run

    def list_session_runs(
        self,
        context: WorkspaceContext,
        session_id: str,
        limit: int = 50,
    ) -> list[ChatRun]:
        require_role(context, Role.VIEWER)
        runs = self.repository.list_session_runs(
            session_id,
            context.workspace_id,
            limit=limit,
            succeeded_only=False,
            user_id=context.user_id,
        )
        return list(reversed(runs))

    def _select_workflow(self, workspace_id: str, overrides: dict[str, str]):
        workflow_id = overrides.get("workflow_id")
        if workflow_id:
            profile = self.repository.get_config_profile(workflow_id, workspace_id)
            if profile is None or profile.profile_type != "workflow":
                raise NotFoundError("工作流配置不存在")
            try:
                self.workflow_catalog.validate(profile.config)
            except ValueError as exc:
                raise ConflictError(str(exc)) from exc
            return profile
        profile = self.repository.get_first_active_profile(workspace_id, "workflow")
        if profile is None:
            raise ConflictError("没有激活的问答工作流")
        try:
            self.workflow_catalog.validate(profile.config)
        except ValueError as exc:
            raise ConflictError(f"当前工作流不可用: {exc}") from exc
        return profile

    @staticmethod
    def _apply_profile_defaults(
        definition: dict[str, Any],
        retrieval: dict[str, Any],
        model: dict[str, Any],
        prompt: dict[str, Any],
        max_context_tokens: int,
    ) -> dict[str, Any]:
        import copy

        result = copy.deepcopy(definition)
        for item in result.get("stages", []):
            stage_type = item.get("type")
            config = item.setdefault("config", {})
            if stage_type == "retrieval.hybrid":
                config.setdefault("candidate_k", retrieval.get("candidate_k", 30))
            elif stage_type == "workflow.adaptive_rag":
                config.setdefault("top_k_per_query", retrieval.get("top_k_per_query", 10))
                config.setdefault("tree_candidate_k", retrieval.get("tree_candidate_k", 40))
                config.setdefault("retrieval_count", retrieval.get("top_k", 8))
                config.setdefault("max_citations", retrieval.get("max_citations", 6))
                config.setdefault(
                    "minimum_dense_score",
                    retrieval.get("adaptive_minimum_dense_score", 0.6),
                )
                config.setdefault(
                    "minimum_evidence_score",
                    retrieval.get(
                        "adaptive_minimum_evidence_score",
                        retrieval.get("minimum_evidence_score", 0.6),
                    ),
                )
                config.setdefault("reranker_model", retrieval.get("reranker_model", ""))
            elif stage_type == "ranking.rerank":
                config.setdefault("top_k", retrieval.get("top_k", 8))
                config.setdefault(
                    "minimum_evidence_score",
                    retrieval.get("minimum_evidence_score", 0.18),
                )
                config.setdefault(
                    "relative_score_ratio",
                    retrieval.get("relative_score_ratio", 0.55),
                )
                config.setdefault(
                    "max_citations",
                    retrieval.get("max_citations", 6),
                )
            elif stage_type == "context.assemble":
                config["max_context_tokens"] = min(
                    int(config.get("max_context_tokens", max_context_tokens)),
                    max_context_tokens,
                )
                config.setdefault(
                    "minimum_evidence_score",
                    retrieval.get("minimum_evidence_score", 0.18),
                )
                config.setdefault(
                    "max_citations",
                    retrieval.get("max_citations", 6),
                )
            elif stage_type == "generation.answer":
                for key in ("system_prompt", "max_tokens"):
                    if key in model:
                        config.setdefault(key, model[key])
                if prompt.get("system_prompt"):
                    config["system_prompt"] = prompt["system_prompt"]
        return result
