from __future__ import annotations

import math
from typing import Any, Sequence

from ..domain.models import DocumentStatus, Evidence
from ..domain.ports import EmbeddingResolverPort, RepositoryPort, VectorIndexPort
from .contracts import AdaptiveRagLanguageModelPort


class LegacyDomainDenseRetriever:
    """Compatibility adapter for legacy RagStage tests; production uses DomainDenseRetriever."""

    def __init__(
        self,
        repository: RepositoryPort,
        index: VectorIndexPort,
        embedding_resolver: EmbeddingResolverPort | None = None,
    ):
        self.repository = repository
        self.index = index
        self.embedding_resolver = embedding_resolver

    def _scope(self, scope: Any, workspace_id: str) -> list[tuple[str, list[str], Any]]:
        scoped_indexes: list[tuple[str, list[str], Any]] = []
        for kb_id in scope.all_kb_ids():
            kb = self.repository.get_knowledge_base(kb_id, workspace_id)
            if kb is None or not kb.active_index_version_id:
                continue
            allowed_versions: list[str] = []
            for document in self.repository.list_documents(kb_id, workspace_id):
                if document.status != DocumentStatus.READY:
                    continue
                if scope.document_ids and document.id not in scope.document_ids:
                    continue
                if scope.tags and not set(scope.tags).intersection(document.metadata.get("tags", [])):
                    continue
                if document.current_version_id:
                    allowed_versions.append(document.current_version_id)
            embedding = None
            if self.embedding_resolver is not None:
                index_version = self.repository.get_index_version(kb.active_index_version_id, workspace_id)
                profile = (
                    self.repository.get_config_profile(index_version.profile_id, workspace_id)
                    if index_version is not None and index_version.profile_id
                    else None
                )
                embedding = self.embedding_resolver.resolve(profile)
            if allowed_versions:
                scoped_indexes.append((kb.active_index_version_id, allowed_versions, embedding))
        return scoped_indexes

    def search(self, query: str, scope: Any, workspace_id: str, top_k: int = 10) -> list[Evidence]:
        hits = []
        for index_id, allowed_versions, embedding in self._scope(scope, workspace_id):
            hits.extend(
                self.index.search_dense(
                    query,
                    [index_id],
                    allowed_versions,
                    limit=top_k,
                    embedding=embedding,
                )
            )
        hits = sorted(hits, key=lambda hit: float(hit["score"]), reverse=True)[:top_k]
        chunks = self.repository.get_chunks([hit["chunk_id"] for hit in hits])
        evidence: list[Evidence] = []
        for hit in hits:
            chunk = chunks.get(hit["chunk_id"])
            if chunk is None:
                continue
            document = self.repository.get_document(chunk.document_id, workspace_id)
            if document is None:
                continue
            evidence.append(
                Evidence(
                    chunk_id=chunk.id,
                    document_id=chunk.document_id,
                    document_version_id=chunk.document_version_id,
                    document_name=document.filename,
                    text=chunk.text,
                    score=float(hit["score"]),
                    page=chunk.page,
                    section=chunk.section,
                    metadata={**chunk.metadata, "dense_score": float(hit["score"])},
                )
            )
        return evidence

    def search_many(
        self,
        rewritten_queries: Sequence[tuple[str, str]],
        scope: Any,
        workspace_id: str,
        *,
        top_k_per_query: int = 10,
        minimum_score: float | None = None,
    ) -> list[Evidence]:
        unique: dict[str, Evidence] = {}
        for strategy, query in rewritten_queries:
            for item in self.search(query, scope, workspace_id, top_k=top_k_per_query):
                source = {"strategy": strategy, "query": query, "dense_score": item.score}
                previous = unique.get(item.chunk_id)
                if previous is None:
                    item.metadata = {**item.metadata, "source_queries": [source]}
                    unique[item.chunk_id] = item
                    continue
                previous.metadata["source_queries"] = [
                    *previous.metadata.get("source_queries", []),
                    source,
                ]
                if item.score > previous.score:
                    item.metadata = {
                        **item.metadata,
                        "source_queries": previous.metadata["source_queries"],
                    }
                    unique[item.chunk_id] = item
        return [
            item for item in unique.values()
            if minimum_score is None or item.score >= minimum_score
        ]


class DomainDenseRetriever:
    """Adaptive retrieval on the shared ResolvedScope, Retriever and PostProcessor contracts."""

    def __init__(self, retriever, postprocessor=None):
        self.retriever = retriever
        self.postprocessor = postprocessor

    @staticmethod
    def _domain(candidate) -> Evidence:
        return Evidence(
            chunk_id=candidate.chunk_id, document_id=candidate.document_id,
            document_version_id=candidate.document_version_id,
            document_name=candidate.document_name, text=candidate.text,
            score=candidate.normalized_score, page=candidate.page, section=candidate.section,
            metadata={
                **dict(candidate.metadata), "evidence_id": candidate.evidence_id,
                "dense_score": candidate.raw_score,
                "source_queries": [dict(candidate.provenance)],
            },
        )

    def _run(self, rewritten_queries, scope, workspace_id, top_k, candidate_limit, minimum_score=None):
        from ..rag.contracts.retrieval import ResolvedScope, RetrievalPlan
        from ..rag.retrieval.postprocessors.pipeline import PostProcessorPipeline
        if not isinstance(scope, ResolvedScope) or scope.workspace_id != workspace_id:
            raise ValueError("Adaptive retrieval requires the Application-resolved scope")
        queries = tuple(query for _strategy, query in rewritten_queries)
        strategies = {query: strategy for strategy, query in rewritten_queries}
        plan = RetrievalPlan(
            original_question=queries[0], queries=queries, route="adaptive", scope=scope,
            top_k=top_k, candidate_limit=candidate_limit,
            metadata={"strategies": strategies},
        )
        candidates = self.retriever.retrieve(plan)
        processor = self.postprocessor or PostProcessorPipeline(
            candidate_limit=top_k, minimum_score=minimum_score, fusion_strategy="max",
        )
        result = processor.process(candidates, plan)
        evidence = []
        for candidate in result.candidates:
            item = self._domain(candidate)
            query = str(candidate.provenance.get("query", ""))
            item.metadata["strategy"] = strategies.get(query, "dense")
            evidence.append(item)
        return evidence

    def search(self, query: str, scope, workspace_id: str, top_k: int = 10) -> list[Evidence]:
        return self._run((("tree", query),), scope, workspace_id, top_k, top_k)

    def search_many(
        self, rewritten_queries: Sequence[tuple[str, str]], scope, workspace_id: str,
        *, top_k_per_query: int = 10, minimum_score: float | None = None,
    ) -> list[Evidence]:
        return self._run(
            rewritten_queries, scope, workspace_id, top_k_per_query, top_k_per_query, minimum_score,
        )


class ApiEntailmentJudge:
    """NLI-compatible three-way judge using the configured generation API."""

    def __init__(self, model: AdaptiveRagLanguageModelPort):
        self.model = model

    def classify(self, premise: str, hypothesis: str) -> str:
        output = self.model.generate(
            [f"Premise: {premise}\nHypothesis: {hypothesis}\nLabel:"],
            system_prompt=(
                "Classify whether the premise entails the hypothesis. "
                "Output exactly one label: Entailment, Neutral, or Contradiction."
            ),
            max_new_tokens=8,
            temperature=0.0,
        )
        value = output.text[0].strip().lower() if output.text else ""
        if "entailment" in value and "not" not in value:
            return "Entailment"
        if "contradiction" in value:
            return "Contradiction"
        return "Neutral"


class TransformerCrossEncoder:
    is_cross_encoder = True
    """BGE-compatible local cross-encoder, loaded lazily on first retrieval request."""

    def __init__(self, model_path: str, device: str = "cpu", max_length: int = 512):
        self.model_path = model_path
        self.device = device
        self.max_length = max_length
        self._tokenizer = None
        self._model = None

    def _load(self) -> None:
        if self._model is not None:
            return
        try:
            import torch
            from transformers import AutoModelForSequenceClassification, AutoTokenizer
        except ImportError as exc:
            raise RuntimeError("Tree cross-encoder requires torch and transformers") from exc
        self._torch = torch
        self._tokenizer = AutoTokenizer.from_pretrained(self.model_path)
        self._model = AutoModelForSequenceClassification.from_pretrained(self.model_path).to(self.device).eval()

    def score(self, query: str, texts: Sequence[str]) -> list[float]:
        if not texts:
            return []
        self._load()
        pairs = [[query, text] for text in texts]
        with self._torch.no_grad():
            inputs = self._tokenizer(
                pairs, padding=True, truncation=True, max_length=self.max_length, return_tensors="pt"
            ).to(self.device)
            logits = self._model(**inputs, return_dict=True).logits.view(-1).float().cpu()
        return [sigmoid_score(item) for item in logits]


def sigmoid_score(value: float) -> float:
    bounded = max(-60.0, min(60.0, float(value)))
    return 1.0 / (1.0 + math.exp(-bounded))

