from __future__ import annotations

from dataclasses import replace
from typing import Any

from ...contracts.retrieval import EvidenceSet


class PostProcessorPipeline:
    stages = ("fuse", "rank", "filter", "expand", "candidate_limit")

    def __init__(
        self,
        *,
        reranker=None,
        minimum_score: float | None = None,
        candidate_limit: int = 10,
        expander=None,
        rrf_k: int = 60,
        fusion_strategy: str = "rrf",
    ):
        self.reranker = reranker
        self.minimum_score = minimum_score
        self.candidate_limit = candidate_limit
        self.expander = expander
        self.rrf_k = rrf_k
        if fusion_strategy not in {"rrf", "max"}:
            raise ValueError("Unknown fusion strategy")
        self.fusion_strategy = fusion_strategy

    def process(self, candidates, plan, already_fused: bool = False) -> EvidenceSet:
        trace: list[dict[str, Any]] = []
        values = list(candidates)
        if already_fused:
            fused = self._deduplicate(values)
            trace.append({"stage": "fuse", "skipped": True, "reason": "retriever_already_fused"})
        else:
            fused = self._rrf(values) if self.fusion_strategy == "rrf" else self._max_score(values)
            trace.append({"stage": "fuse", "skipped": False, "input": len(values), "output": len(fused)})
        if self.reranker is not None and fused:
            scores = self.reranker.score(plan.original_question, [item.text for item in fused])
            if len(scores) != len(fused):
                raise ValueError("Reranker score count differs from candidate count")
            fused = [replace(item, normalized_score=float(score)) for item, score in zip(fused, scores, strict=True)]
        fused.sort(key=lambda item: item.normalized_score, reverse=True)
        trace.append({"stage": "rank", "output": len(fused)})
        if self.minimum_score is not None:
            fused = [item for item in fused if item.normalized_score >= self.minimum_score]
        trace.append({"stage": "filter", "output": len(fused)})
        if self.expander is not None and fused:
            expanded = list(self.expander.expand(tuple(fused), plan))
            allowed_versions = set(plan.scope.document_version_ids)
            allowed_indexes = set(plan.scope.index_version_ids)
            fused = [item for item in expanded if item.document_version_id in allowed_versions and item.index_version_id in allowed_indexes]
        trace.append({"stage": "expand", "output": len(fused)})
        limit = min(self.candidate_limit, plan.top_k)
        fused = fused[:limit]
        trace.append({"stage": "candidate_limit", "output": len(fused), "limit": limit})
        return EvidenceSet(tuple(fused), tuple(trace), sum(max(1, len(item.text) // 2) for item in fused))

    def _deduplicate(self, values):
        by_id = {}
        for item in values:
            current = by_id.get(item.evidence_id)
            if current is None or item.normalized_score > current.normalized_score:
                by_id[item.evidence_id] = item
        return list(by_id.values())

    def _max_score(self, values):
        fused = self._deduplicate(values)
        return [replace(item, normalized_score=item.raw_score) for item in fused]

    def _rrf(self, values):
        scores: dict[str, float] = {}
        by_retriever: dict[str, list] = {}
        for item in values:
            by_retriever.setdefault(item.retriever, []).append(item)
        for items in by_retriever.values():
            items.sort(key=lambda item: item.raw_score, reverse=True)
            for rank, item in enumerate(items, 1):
                scores[item.evidence_id] = scores.get(item.evidence_id, 0.0) + 1.0 / (self.rrf_k + rank)
        deduplicated = self._deduplicate(values)
        return [replace(item, normalized_score=scores.get(item.evidence_id, 0.0)) for item in deduplicated]
