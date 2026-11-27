from __future__ import annotations

from dataclasses import dataclass, field
from typing import Any, Protocol, Sequence


@dataclass(slots=True)
class GenerationOutput:
    text: list[str]
    log_prob: list[list[float] | None] | None = None
    prompt_tokens: int = 0
    completion_tokens: int = 0


class AdaptiveRagLanguageModelPort(Protocol):
    calls: list[dict[str, Any]]

    def generate(
        self,
        inputs: Sequence[str],
        *,
        system_prompt: str = "",
        max_new_tokens: int = 512,
        do_sample: bool = False,
        temperature: float = 0.0,
        top_p: float = 1.0,
        num_return_sequences: int = 1,
        stop: Sequence[str] | None = None,
        output_log_probs: bool = False,
    ) -> GenerationOutput: ...


class CrossEncoderRerankerPort(Protocol):
    def score(self, query: str, texts: Sequence[str]) -> list[float]: ...


class EntailmentPort(Protocol):
    def classify(self, premise: str, hypothesis: str) -> str: ...


class DomainBm25Port(Protocol):
    def replace_index(self, index_version_id: str, records: Sequence[dict[str, Any]]) -> None: ...

    def delete_index(self, index_version_id: str) -> None: ...

    def search(
        self,
        query: str,
        index_version_ids: Sequence[str],
        document_version_ids: Sequence[str],
        limit: int = 10,
    ) -> list[dict[str, Any]]: ...


@dataclass(slots=True)
class TreeUsage:
    llm_calls: int = 0
    prompt_tokens: int = 0
    completion_tokens: int = 0
    rerank_calls: int = 0
    entailment_calls: int = 0
    traces: list[dict[str, Any]] = field(default_factory=list)
