from __future__ import annotations

import logging
import time
from contextlib import contextmanager
from typing import Any, Iterator

from ..rag.contracts.base import ContractError, TraceRecorder

logger = logging.getLogger(__name__)


class StructuredTracer:
    def __init__(self, logger_name: str = "rag.trace"):
        self.recorder = TraceRecorder()
        self.logger = logging.getLogger(logger_name)

    @contextmanager
    def component(
        self,
        kind: str,
        name: str,
        *,
        version: str = "1.0",
        config: dict[str, Any] | None = None,
        input_count: int | None = None,
        metadata: dict[str, Any] | None = None,
    ) -> Iterator[dict[str, Any]]:
        started = time.perf_counter()
        state: dict[str, Any] = {"output_count": None, "fallback": ""}
        try:
            yield state
        except ContractError as exc:
            record = self.recorder.record(
                kind=kind, name=name, version=version, config=config,
                duration_ms=(time.perf_counter() - started) * 1000,
                input_count=input_count, error=exc, metadata=metadata,
            )
            self.logger.error("rag_component", extra={"rag_trace": record})
            raise
        else:
            record = self.recorder.record(
                kind=kind, name=name, version=version, config=config,
                duration_ms=(time.perf_counter() - started) * 1000,
                input_count=input_count, output_count=state.get("output_count"),
                fallback=state.get("fallback", ""), metadata=metadata,
            )
            state["trace"] = record
            self.logger.info("rag_component", extra={"rag_trace": record})


def job_trace(**fields: Any) -> dict[str, Any]:
    allowed = {
        "event_id", "job_type", "aggregate_id", "workspace_id", "attempt", "trace_id",
        "duration_ms", "error_code", "status",
    }
    return {key: value for key, value in fields.items() if key in allowed}
