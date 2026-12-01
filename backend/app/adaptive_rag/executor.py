from __future__ import annotations

from typing import Any

from ..domain.models import Evidence, RagState
from ..domain.ports import (
    ChatModelResolverPort,
    EmbeddingResolverPort,
    RepositoryPort,
    RerankerPort,
    VectorIndexPort,
)
from .api_language_model import ApiLanguageModel
from .contracts import CrossEncoderRerankerPort
from .dimensions import DimensionPredictor, normalize_question
from .prompting import (
    conversation_history_text,
    documents_text,
    requires_detailed_answer,
    retrieve_answer,
    simple_prompt,
    single_hop_prompt,
)
from .retrieval import ApiEntailmentJudge, DomainDenseRetriever
from .rewrite import MultiStrategyQueryRewriter
from .routing import BM25_RETRIEVAL, SIMPLE, TREE_RETRIEVAL, apply_rules, platform_route
from .tree import TreeRetrievalGenerator


class AdaptiveRagExecutor:
    def __init__(
        self,
        repository: RepositoryPort,
        vector_index: VectorIndexPort,
        model_resolver: ChatModelResolverPort,
        reranker: CrossEncoderRerankerPort | RerankerPort,
        embedding_resolver: EmbeddingResolverPort | None = None,
    ):
        self.retriever = DomainDenseRetriever(repository, vector_index, embedding_resolver)
        self.model_resolver = model_resolver
        self.reranker = reranker

    def execute(self, state: RagState, config: dict[str, Any]) -> RagState:
        model = ApiLanguageModel(
            self.model_resolver.resolve(state.config_snapshot.get("_model_profile")),
            supports_logprobs=bool(config.get("api_logprobs", True)),
        )
        question = normalize_question(state.request.question)
        history = state.request.history
        detailed_answer = requires_detailed_answer(question)
        dimensions, dimension_trace = DimensionPredictor(
            model, config.get("dimensions", {})
        ).predict(question, history=history)
        route = apply_rules(dimensions)
        state.rewritten_question = question
        state.complexity_dimensions = dimensions
        state.query_type = platform_route(route)
        state.route_reason = "AdaptiveRAG ComplexityLabeler.apply_rules"
        state.trace[-1].update(
            {
                "route": route,
                "dimensions": dimensions,
                "dimension_prediction": dimension_trace,
                "question_normalized": question,
                "history_turns": len(history),
                "detailed_answer": detailed_answer,
            }
        )

        if route == SIMPLE:
            output = model.generate(
                [simple_prompt(question, history=history)],
                system_prompt=str(
                    config.get(
                        "simple_system_prompt",
                        "Follow the user's response instructions."
                        if detailed_answer
                        else "Answer the question concisely.",
                    )
                ),
                max_new_tokens=self._generation_max_tokens(question, config),
                temperature=0.0,
            )
            raw_answer = output.text[0]
            state.answer = retrieve_answer(raw_answer, full=detailed_answer) or raw_answer
            state.evidence = []
            state.citations = []
            state.context = ""
        else:
            if route == BM25_RETRIEVAL:
                self._execute_single_hop(state, config, model, question, history=history)
            elif route == TREE_RETRIEVAL:
                reranker = self._resolve_reranker(config)
                self._require_cross_encoder(reranker, config)
                self._execute_tree(state, config, model, question, reranker, history=history)
            else:  # defensive: apply_rules is total.
                raise ValueError(f"Unsupported AdaptiveRAG route: {route}")

        state.trace[-1].update(
            {
                "answer_chars": len(state.answer),
                "retrieval_rounds": state.retrieval_rounds,
                "api_usage": {
                    "calls": model.total_api_calls,
                    "generation_batches": len(model.calls),
                    "prompt_tokens": sum(item["prompt_tokens"] for item in model.calls),
                    "completion_tokens": sum(item["completion_tokens"] for item in model.calls),
                    "logprobs_supported": model.supports_logprobs,
                },
                "generation_count": 1 if route != TREE_RETRIEVAL else "tree_internal",
            }
        )
        return state

    @staticmethod
    def _generation_max_tokens(question: str, config: dict[str, Any]) -> int:
        configured = int(config.get("max_tokens", 1024))
        if requires_detailed_answer(question):
            return max(configured, int(config.get("detailed_max_tokens", 2048)))
        return configured

    def _resolve_reranker(self, config: dict[str, Any]):
        if hasattr(self.reranker, "for_model"):
            return self.reranker.for_model(str(config.get("reranker_model", "")))
        return self.reranker

    @staticmethod
    def _require_cross_encoder(reranker, config: dict[str, Any]) -> None:
        if not getattr(reranker, "is_cross_encoder", False) and not config.get(
            "allow_lexical_fallback", False
        ):
            raise RuntimeError(
                "AdaptiveRAG dense retrieval requires a CrossEncoder; lexical fallback is disabled"
            )

    def _rerank(
        self,
        question: str,
        candidates: list[Evidence],
        config: dict[str, Any],
        reranker,
    ) -> list[Evidence]:
        scores = reranker.score(question, [item.text for item in candidates])
        if len(scores) != len(candidates):
            raise ValueError("Reranker score count does not match candidate count")
        for item, score in zip(candidates, scores, strict=True):
            item.score = float(score)
            item.metadata = {**item.metadata, "rerank_score": float(score)}
        ranked = sorted(candidates, key=lambda item: item.score, reverse=True)
        minimum = float(config.get("minimum_evidence_score", 0.6))
        top_k = int(config.get("retrieval_count", 8))
        filtered = [item for item in ranked if item.score >= minimum][:top_k]
        return filtered

    def _execute_single_hop(
        self,
        state: RagState,
        config: dict[str, Any],
        model: ApiLanguageModel,
        question: str,
        *,
        history: list[dict[str, str]],
    ) -> None:
        rewritten_queries, rewrite_trace = MultiStrategyQueryRewriter(model).rewrite(
            question,
            history=history,
        )
        candidates = self.retriever.search_many(
            rewritten_queries,
            state.request.scope,
            state.request.workspace_id,
            top_k_per_query=int(config.get("top_k_per_query", 10)),
        )
        minimum = float(config.get("minimum_dense_score", 0.6))
        top_k = int(config.get("retrieval_count", 8))
        ranked = sorted(candidates, key=lambda item: item.score, reverse=True)
        retained = [item for item in ranked if item.score >= minimum][:top_k]
        max_citations = int(config.get("max_citations", 6))
        evidence = retained[:max_citations]
        state.evidence = evidence
        state.retrieval_rounds = len(rewritten_queries)
        state.context = documents_text(evidence)
        state.citations = [item.citation(index) for index, item in enumerate(evidence, start=1)]
        state.trace[-1].update(
            {
                "query_rewrite": rewrite_trace,
                "candidate_count": len(candidates),
                "retained_count": len(retained),
                "citation_count": len(evidence),
                "retrieval_mode": "dense_only_multi_query",
                "ranking_mode": "dense_score",
                "minimum_dense_score": minimum,
            }
        )
        demos = config.get("demos", [])
        prompt = single_hop_prompt(
            question,
            evidence,
            demo=demos[0] if demos else None,
            domain_postfix=str(config.get("domain_postfix", "")),
            history=history,
        )
        output = model.generate(
            [prompt],
            system_prompt=str(
                config.get(
                    "single_hop_system_prompt",
                    "You are a domain RAG assistant. Ground factual claims in useful evidence.",
                )
            ),
            max_new_tokens=self._generation_max_tokens(question, config),
            temperature=0.0,
        )
        raw_answer = output.text[0]
        detailed_answer = requires_detailed_answer(question)
        state.answer = retrieve_answer(raw_answer, full=detailed_answer) or raw_answer

    def _execute_tree(
        self,
        state: RagState,
        config: dict[str, Any],
        model: ApiLanguageModel,
        question: str,
        reranker,
        *,
        history: list[dict[str, str]],
    ) -> None:
        history_text = conversation_history_text(history)
        tree_question = (
            f"Previous conversation:\n{history_text}\n\nCurrent question: {question}"
            if history_text
            else question
        )
        candidates = self.retriever.search(
            tree_question,
            state.request.scope,
            state.request.workspace_id,
            top_k=int(config.get("tree_candidate_k", 40)),
        )
        state.retrieval_rounds = 1
        state.trace[-1].update(
            {
                "candidate_count": len(candidates),
                "retrieval_mode": "dense_only_tree_candidates",
            }
        )
        if not candidates:
            state.answer = "当前知识库中没有足够的候选文档执行 Tree-Retrieval。"
            state.evidence = []
            state.citations = []
            state.context = ""
            return
        generator = TreeRetrievalGenerator(
            model,
            reranker,
            ApiEntailmentJudge(model),
            config.get("tree", {}),
        )
        state.answer, tree_trace = generator.generate(tree_question, candidates)
        state.trace[-1]["tree"] = tree_trace
        reranked = self._rerank(tree_question, candidates, config, reranker)
        evidence = reranked[: int(config.get("max_citations", 6))]
        state.trace[-1]["citation_count"] = len(evidence)
        state.evidence = evidence
        state.context = documents_text(evidence)
        state.citations = [item.citation(index) for index, item in enumerate(evidence, start=1)]
