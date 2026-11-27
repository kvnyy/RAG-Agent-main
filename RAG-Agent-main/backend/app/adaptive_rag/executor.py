from __future__ import annotations

from typing import Any

from ..domain.models import RagState
from ..domain.ports import Bm25IndexPort, ChatModelResolverPort, RepositoryPort, RerankerPort
from .api_language_model import ApiLanguageModel
from .contracts import CrossEncoderRerankerPort
from .dimensions import DimensionPredictor, normalize_question
from .prompting import bm25_prompt, documents_text, retrieve_answer, simple_prompt
from .retrieval import ApiEntailmentJudge, DomainBm25Retriever
from .routing import BM25_RETRIEVAL, SIMPLE, TREE_RETRIEVAL, apply_rules, platform_route
from .tree import TreeRetrievalGenerator


class AdaptiveRagExecutor:
    def __init__(
        self,
        repository: RepositoryPort,
        bm25_index: Bm25IndexPort,
        model_resolver: ChatModelResolverPort,
        reranker: CrossEncoderRerankerPort | RerankerPort,
    ):
        self.retriever = DomainBm25Retriever(repository, bm25_index)
        self.model_resolver = model_resolver
        self.reranker = reranker

    def execute(self, state: RagState, config: dict[str, Any]) -> RagState:
        model = ApiLanguageModel(
            self.model_resolver.resolve(state.config_snapshot.get("_model_profile")),
            supports_logprobs=bool(config.get("api_logprobs", True)),
        )
        question = normalize_question(state.request.question)
        dimensions, dimension_trace = DimensionPredictor(
            model, config.get("dimensions", {})
        ).predict(question)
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
            }
        )

        if route == SIMPLE:
            output = model.generate(
                [simple_prompt(question)],
                system_prompt=str(config.get("simple_system_prompt", "Answer the question concisely.")),
                max_new_tokens=int(config.get("max_tokens", 1024)),
                temperature=0.0,
            )
            raw_answer = output.text[0]
            state.answer = retrieve_answer(raw_answer) or raw_answer
            state.evidence = []
            state.citations = []
            state.context = ""
        else:
            top_k = int(config.get("retrieval_count", 10))
            evidence = self.retriever.search(
                question, state.request.scope, state.request.workspace_id, top_k=top_k
            )
            state.evidence = evidence
            state.retrieval_rounds = 1
            state.context = documents_text(evidence)
            state.citations = [item.citation(index) for index, item in enumerate(evidence, start=1)]
            state.trace[-1]["candidate_count"] = len(evidence)
            if route == BM25_RETRIEVAL:
                demos = config.get("demos", [])
                prompt = bm25_prompt(
                    question,
                    evidence,
                    demo=demos[0] if demos else None,
                    domain_postfix=str(config.get("domain_postfix", "")),
                )
                output = model.generate(
                    [prompt],
                    system_prompt=str(
                        config.get(
                            "bm25_system_prompt",
                            "You are a domain RAG assistant. Ground factual claims in useful evidence.",
                        )
                    ),
                    max_new_tokens=int(config.get("max_tokens", 1024)),
                    temperature=0.0,
                )
                raw_answer = output.text[0]
                state.answer = retrieve_answer(raw_answer) or raw_answer
            elif route == TREE_RETRIEVAL:
                if not evidence:
                    raise RuntimeError("Tree-Retrieval requires initial domain evidence")
                generator = TreeRetrievalGenerator(
                    model,
                    self.reranker,
                    ApiEntailmentJudge(model),
                    config.get("tree", {}),
                )
                state.answer, tree_trace = generator.generate(question, evidence)
                state.trace[-1]["tree"] = tree_trace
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
