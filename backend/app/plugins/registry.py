from __future__ import annotations

import importlib.metadata
import logging
from dataclasses import dataclass, field
from typing import Any

from ..domain.models import RagState
from ..domain.ports import RagStage

logger = logging.getLogger(__name__)


@dataclass(slots=True)
class PluginDescriptor:
    name: str
    version: str
    contract_version: str
    kind: str
    description: str = ""
    config_schema: dict[str, Any] = field(default_factory=dict)


class PluginRegistry:
    def __init__(self):
        self._stages: dict[str, RagStage] = {}
        self._descriptors: dict[str, PluginDescriptor] = {}

    def register_stage(
        self,
        stage: RagStage,
        *,
        version: str = "1.0.0",
        description: str = "",
        config_schema: dict[str, Any] | None = None,
    ) -> None:
        self._stages[stage.name] = stage
        self._descriptors[stage.name] = PluginDescriptor(
            name=stage.name,
            version=version,
            contract_version=stage.contract_version,
            kind="rag_stage",
            description=description,
            config_schema=config_schema or {},
        )

    def get_stage(self, name: str) -> RagStage | None:
        return self._stages.get(name)

    def list_plugins(self) -> list[PluginDescriptor]:
        return sorted(self._descriptors.values(), key=lambda item: (item.kind, item.name))

    def discover_entry_points(self) -> None:
        try:
            entry_points = importlib.metadata.entry_points()
            entries = (
                entry_points.select(group="rag_platform.stages")
                if hasattr(entry_points, "select")
                else entry_points.get("rag_platform.stages", [])
            )
        except Exception as exc:
            logger.warning("插件发现失败: %s", exc)
            return
        for entry in entries:
            try:
                loaded = entry.load()
                stage = loaded() if isinstance(loaded, type) else loaded
                if not getattr(stage, "contract_version", None):
                    raise ValueError("插件缺少 contract_version")
                self.register_stage(stage, description=f"Entry point: {entry.value}")
                logger.info("已加载插件 %s", entry.name)
            except Exception as exc:
                logger.exception("插件 %s 加载失败: %s", getattr(entry, "name", "?"), exc)


def validate_workflow(definition: dict[str, Any], registry: PluginRegistry) -> None:
    stages = definition.get("stages", [])
    if not isinstance(stages, list) or not stages:
        raise ValueError("工作流至少需要一个阶段")
    stage_types = []
    composite_capabilities: set[str] = set()
    for item in stages:
        if not isinstance(item, dict) or not item.get("type"):
            raise ValueError("工作流阶段格式不合法")
        stage = registry.get_stage(item["type"])
        if stage is None:
            raise ValueError(f"未知工作流阶段: {item['type']}")
        stage_types.append(item["type"])
        composite_capabilities.update(getattr(stage, "provides", ()))
    if not any(stage_type.startswith("retrieval.") for stage_type in stage_types) and "retrieval" not in composite_capabilities:
        raise ValueError("工作流必须包含检索阶段")
    required = {
        "ranking.rerank": "重排",
        "context.assemble": "上下文装配",
        "generation.answer": "答案生成",
        "validation.citation": "引用校验",
    }
    missing = [label for stage_type, label in required.items() if stage_type not in stage_types]
    required_capabilities = {"ranking", "context", "generation", "validation"}
    if missing and not required_capabilities.issubset(composite_capabilities):
        raise ValueError(f"工作流缺少必备阶段: {', '.join(missing)}")


def run_workflow(definition: dict[str, Any], state: RagState, registry: PluginRegistry) -> RagState:
    validate_workflow(definition, registry)
    for item in definition["stages"]:
        stage = registry.get_stage(item["type"])
        if stage is None:
            raise ValueError(f"未注册工作流阶段: {item['type']}")
        started = {"stage": stage.name, "status": "started"}
        state.trace.append(started)
        if state.event_sink:
            state.event_sink("stage.started", started)
        try:
            state = stage.execute(state, item.get("config", {}))
            state.trace[-1].update({"status": "completed"})
            if state.event_sink:
                state.event_sink("stage.completed", state.trace[-1])
                if stage.name.startswith("retrieval.") or "retrieval" in getattr(stage, "provides", ()):
                    state.event_sink(
                        "retrieval.completed",
                        {
                            "stage": stage.name,
                            "candidate_count": len(state.evidence),
                            "retrieval_rounds": state.retrieval_rounds,
                        },
                    )
        except Exception as exc:
            state.trace[-1].update({"status": "failed", "error": str(exc)})
            if state.event_sink:
                state.event_sink("stage.completed", state.trace[-1])
            raise
    return state

class PluginRegistryAdapter:
    """Expose legacy stages through the typed component catalog without changing RagStage."""

    def __init__(self, legacy: PluginRegistry, components):
        from ..rag.contracts.components import ComponentDescriptor
        self.legacy = legacy
        self.components = components
        self._descriptor_type = ComponentDescriptor

    def synchronize(self) -> None:
        for descriptor in self.legacy.list_plugins():
            component = self._descriptor_type(
                kind=descriptor.kind, name=descriptor.name,
                contract_version="1.0", version=descriptor.version,
                config_schema=descriptor.config_schema, description=descriptor.description,
            )
            self.components.register(
                component, lambda _config, name=descriptor.name: self.legacy.get_stage(name), replace=True,
            )



class LegacyWorkflowAdapter:
    """Compatibility boundary for persisted legacy RagStage workflow snapshots."""

    removal_window = "Slice 6 independent contract"

    def __init__(self, registry: PluginRegistry):
        self.registry = registry

    @staticmethod
    def supports(name: str) -> bool:
        return bool(name)

    def validate(self, definition: dict[str, Any]) -> None:
        validate_workflow(dict(definition), self.registry)

    def execute(self, definition, state: RagState, execution) -> RagState:
        state.config_snapshot = {
            **state.config_snapshot,
            "_resolved_scope": execution.resolved_scope,
            "_model_port": execution.chat_model,
        }
        return run_workflow(dict(definition), state, self.registry)
