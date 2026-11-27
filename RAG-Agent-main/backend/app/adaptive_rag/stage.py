from __future__ import annotations

from typing import Any

from ..domain.models import RagState
from .executor import AdaptiveRagExecutor


class AdaptiveRagStage:
    """Composite stage: routing, retrieval, generation and citation mapping."""

    name = "workflow.adaptive_rag"
    contract_version = "1.0"
    provides = frozenset({"retrieval", "ranking", "context", "generation", "validation"})

    def __init__(self, executor: AdaptiveRagExecutor):
        self.executor = executor

    def execute(self, state: RagState, config: dict[str, Any]) -> RagState:
        return self.executor.execute(state, config)
