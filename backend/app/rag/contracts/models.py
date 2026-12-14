from __future__ import annotations

from collections.abc import Callable, Iterator, Sequence
from typing import Protocol, runtime_checkable

from .generation import PromptRequest, RawGeneration


@runtime_checkable
class ChatModelPort(Protocol):
    model_id: str
    capabilities: frozenset[str]
    def generate(self, request: PromptRequest) -> RawGeneration: ...
    def generate_stream(
        self, request: PromptRequest, cancel: Callable[[], bool] | None = None
    ) -> Iterator[str]: ...
    def health(self) -> bool: ...


@runtime_checkable
class EmbeddingPort(Protocol):
    model_id: str
    dimensions: int
    def embed_texts(self, texts: Sequence[str]) -> list[list[float]]: ...
    def embed_query(self, query: str) -> list[float]: ...


@runtime_checkable
class RerankerPort(Protocol):
    model_id: str
    score_semantics: str
    def score(self, query: str, texts: Sequence[str]) -> list[float]: ...
