from __future__ import annotations

from copy import deepcopy
from typing import Mapping

from .runtime import WorkflowExecution


class AdaptiveWorkflow:
    """Runtime adapter; the executor owns classification/routing, not scope or model assembly."""

    def __init__(self, executor):
        self.executor = executor

    @staticmethod
    def validate(definition: Mapping) -> None:
        stages = definition.get("stages", [])
        if len(stages) != 1 or stages[0].get("type") != "workflow.adaptive_rag":
            raise ValueError("Adaptive workflow requires one workflow.adaptive_rag stage")

    def execute(self, definition, state, execution: WorkflowExecution):
        config = deepcopy(dict(definition["stages"][0].get("config", {})))
        state.config_snapshot = {
            **state.config_snapshot,
            "_resolved_scope": execution.resolved_scope,
            "_model_port": execution.chat_model,
        }
        return self.executor.execute(state, config)
