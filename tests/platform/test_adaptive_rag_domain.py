from __future__ import annotations

import json
import subprocess
import sys
from collections.abc import Sequence
from pathlib import Path
from types import SimpleNamespace

import pytest

from backend.app.adaptive_rag.api_language_model import (
    ApiLanguageModel,
)
from backend.app.adaptive_rag.contracts import GenerationOutput
from backend.app.adaptive_rag.dimensions import DimensionPredictor
from backend.app.adaptive_rag.executor import AdaptiveRagExecutor
from backend.app.adaptive_rag.prompting import (
    TREE_SYSTEM_PROMPT,
    USEFUL_SYSTEM_PROMPT,
    retrieve_answer,
)
from backend.app.adaptive_rag.retrieval import sigmoid_score
from backend.app.adaptive_rag.routing import (
    BM25_RETRIEVAL,
    SIMPLE,
    TREE_RETRIEVAL,
    all_dimension_combinations,
    apply_rules,
)
from backend.app.adaptive_rag.stage import AdaptiveRagStage
from backend.app.adaptive_rag.tree import (
    SortedReranker,
    SubResult,
    TreeRetrievalGenerator,
    TreeSearchConfig,
    TreeWorldModel,
)
from backend.app.domain.models import (
    DocumentStatus,
    Evidence,
    RagRequest,
    RagState,
    RunScope,
)
from backend.app.infrastructure.bm25 import PersistentBm25Index
from backend.app.plugins.registry import PluginRegistry, validate_workflow


def test_all_32_dimension_combinations_follow_original_priority():
    combinations = list(all_dimension_combinations())
    assert len(combinations) == 32
    for dims in combinations:
        high_count = sum(dims[name] == "high" for name in ("temporal", "specificity", "precision", "ambiguity"))
        expected = (
            SIMPLE
            if dims["commonsense"] == "high" and dims["ambiguity"] == "low"
            else TREE_RETRIEVAL
            if high_count >= 3
            else BM25_RETRIEVAL
        )
        assert apply_rules(dims) == expected
    assert apply_rules({"commonsense": "high", "temporal": "high", "specificity": "high", "precision": "high", "ambiguity": "low"}) == SIMPLE


class FakeChatModel:
    def __init__(self, dimensions):
        self.dimensions = dimensions
        self.prompts = []
        self.max_tokens = []

    def generate(self, system_prompt, user_prompt, max_tokens=1000):
        self.prompts.append((system_prompt, user_prompt))
        self.max_tokens.append(max_tokens)
        if "expert semantic analyst" in system_prompt:
            return json.dumps(self.dimensions)
        if "rewriting methods" in user_prompt:
            return (
                "GeneralSearchRewriting: 设备 标准 保修期\n"
                "CoreContentExtraction: 设备保修期限\n"
                "reason: Cover both a general search and a compact semantic query."
            )
        if "domain RAG assistant" in system_prompt:
            return "Evidence supports the result. The answer is grounded."
        return "The answer is direct."


class FakeResolver:
    def __init__(self, model):
        self.model = model

    def resolve(self, _profile):
        return self.model


class FakeDense:
    def __init__(self):
        self.calls = 0
        self.queries = []
        self.expected_embedding = None
        self.hits = [{"chunk_id": "c1", "score": 3.2}]

    def search_dense(self, query, index_ids, version_ids, limit=10, embedding=None):
        self.calls += 1
        self.queries.append(query)
        assert embedding is self.expected_embedding
        assert index_ids == ["idx"]
        assert version_ids == ["v1"]
        return self.hits

    def search(self, *_args, **_kwargs):
        raise AssertionError("AdaptiveRAG must not call sparse/RRF search")


class FakeRepo:
    def __init__(self):
        self.kb = SimpleNamespace(active_index_version_id="idx")
        self.document = SimpleNamespace(
            id="d1",
            filename="manual.txt",
            status=DocumentStatus.READY,
            current_version_id="v1",
            metadata={},
        )
        self.chunk = SimpleNamespace(
            id="c1",
            document_id="d1",
            document_version_id="v1",
            text="设备标准保修期为两年",
            page=1,
            section="保修",
            metadata={},
        )
        self.chunk2 = SimpleNamespace(
            id="c2",
            document_id="d1",
            document_version_id="v1",
            text="密码每九十天轮换一次",
            page=1,
            section="安全",
            metadata={},
        )
        self.index_version = SimpleNamespace(profile_id="index-profile")
        self.index_profile = SimpleNamespace(id="index-profile")

    def get_knowledge_base(self, _kb_id, _workspace_id):
        return self.kb

    def list_documents(self, _kb_id, _workspace_id):
        return [self.document]

    def get_chunks(self, _ids):
        return {"c1": self.chunk, "c2": self.chunk2}

    def get_document(self, _document_id, _workspace_id):
        return self.document

    def get_index_version(self, _version_id, _workspace_id):
        return self.index_version

    def get_config_profile(self, _profile_id, _workspace_id):
        return self.index_profile


class FixedReranker:
    is_cross_encoder = True

    def score(self, _query, texts):
        return [float(len(text)) for text in texts]


def make_state():
    return RagState(
        request=RagRequest(
            workspace_id="w",
            user_id="u",
            question="  设备保修期是多久  ",
            scope=RunScope(knowledge_base_ids=["kb"]),
        ),
        trace=[{}],
    )


def make_executor(dimensions):
    complete_dimensions = {name: "low" for name in ("commonsense", "temporal", "specificity", "precision", "ambiguity")}
    complete_dimensions.update(dimensions)
    chat = FakeChatModel(complete_dimensions)
    index = FakeDense()
    executor = AdaptiveRagExecutor(FakeRepo(), index, FakeResolver(chat), FixedReranker())
    return executor, chat, index


def test_simple_route_generates_once_without_retrieval():
    executor, chat, index = make_executor({"commonsense": "high", "ambiguity": "low"})
    state = executor.execute(make_state(), {"dimensions": {"examples": []}})
    assert state.answer == "direct"
    assert state.query_type == "direct"
    assert index.calls == 0
    assert state.retrieval_rounds == 0
    assert len(chat.prompts) == 2  # dimensions + one answer generation
    assert "Doc1" not in chat.prompts[-1][1]


def test_single_hop_route_uses_multi_query_dense_evidence_and_only_first_demo():
    executor, chat, index = make_executor({"commonsense": "low", "precision": "high"})
    executor.reranker.score = lambda *_args: (_ for _ in ()).throw(
        AssertionError("single-hop must not call a reranker")
    )
    demos = [
        {"question": "demo one", "rationale": "The answer is one.", "documents": []},
        {"question": "demo two", "rationale": "The answer is two.", "documents": []},
    ]
    state = executor.execute(make_state(), {"dimensions": {"examples": []}, "demos": demos})
    assert state.answer == "grounded"
    assert state.query_type == "single_hop"
    assert index.calls == 2
    assert index.queries == ["设备 标准 保修期", "设备保修期限"]
    assert len(chat.prompts) == 3  # dimensions + query rewriting + one answer generation
    prompt = chat.prompts[-1][1]
    assert "设备标准保修期为两年" in prompt
    assert "demo one" in prompt and "demo two" not in prompt
    assert state.citations[0].chunk_id == "c1"
    assert state.trace[-1]["candidate_count"] == 1
    assert state.trace[-1]["retrieval_mode"] == "dense_only_multi_query"
    assert state.trace[-1]["ranking_mode"] == "dense_score"


def test_detailed_answer_preserves_all_text_after_final_answer_marker():
    paragraphs = "第一部分，说明模块职责、入口和依赖关系。" + "模块说明应当具体。" * 40
    paragraphs += "\n\n第二部分，梳理调用链、异常传播和配置项。" + "开发者应当逐项核对。" * 40
    raw = "Brief reasoning. The answer is " + paragraphs
    answer = retrieve_answer(raw, full=True)
    assert answer == paragraphs
    assert len(answer) >= 500
    assert "第二部分" in answer


def test_single_hop_uses_history_and_allows_detailed_generation_length():
    executor, chat, _index = make_executor({"commonsense": "low", "precision": "high"})
    state = make_state()
    state.request.question = "怎么梳理这个仓库的调用链？用中文回答，至少500字"
    state.request.history = [
        {"question": "我要接手这个 Python 仓库", "answer": "需要先核对入口函数和模块依赖。"}
    ]
    result = executor.execute(state, {"dimensions": {"examples": []}, "max_tokens": 1024})
    assert result.trace[-1]["history_turns"] == 1
    assert result.trace[-1]["detailed_answer"] is True
    assert chat.max_tokens[-1] == 2048
    for _system, prompt in chat.prompts:
        assert "我要接手这个 Python 仓库" in prompt
        assert "需要先核对入口函数和模块依赖" in prompt
    assert "COMPLETE response" in chat.prompts[-1][1]


def test_single_hop_filters_low_scoring_evidence_before_prompt():
    executor, chat, index = make_executor({"commonsense": "low", "precision": "high"})
    index.hits = [{"chunk_id": "c1", "score": 0.2}]
    state = executor.execute(make_state(), {"dimensions": {"examples": []}})
    assert index.calls == 2
    assert state.evidence == []
    assert state.citations == []
    assert "Doc1" not in chat.prompts[-1][1]


def test_tree_route_rejects_silent_lexical_reranker_fallback():
    executor, _chat, index = make_executor({
        "commonsense": "low",
        "temporal": "high",
        "specificity": "high",
        "precision": "high",
        "ambiguity": "low",
    })
    executor.reranker.is_cross_encoder = False
    with pytest.raises(RuntimeError, match="lexical fallback is disabled"):
        executor.execute(make_state(), {"dimensions": {"examples": []}})
    assert index.calls == 0


def test_dense_retriever_uses_embedding_from_active_index_profile():
    executor, _chat, index = make_executor({"commonsense": "low", "precision": "high"})
    embedding = object()

    class EmbeddingResolver:
        def resolve(self, profile):
            assert profile.id == "index-profile"
            return embedding

    executor.retriever.embedding_resolver = EmbeddingResolver()
    index.expected_embedding = embedding
    executor.execute(make_state(), {"dimensions": {"examples": []}})
    assert index.calls == 2


def test_cross_encoder_logits_are_converted_to_probability_scores():
    assert sigmoid_score(0.0) == 0.5
    assert sigmoid_score(10.0) > 0.999
    assert sigmoid_score(-10.0) < 0.001


def test_tree_route_filters_final_citations_by_original_question(monkeypatch):
    executor, _chat, index = make_executor({
        "commonsense": "low",
        "temporal": "high",
        "specificity": "high",
        "precision": "high",
        "ambiguity": "high",
    })
    index.hits = [{"chunk_id": "c1", "score": 3.2}, {"chunk_id": "c2", "score": 2.1}]
    executor.reranker.score = lambda _query, texts: [0.9 if "保修" in text else 0.1 for text in texts]

    class Generator:
        def __init__(self, *_args, **_kwargs):
            pass

        def generate(self, _question, _candidates):
            return "two years", {"terminal_path": [], "used_evidence_ids": ("c1",)}

    monkeypatch.setattr("backend.app.adaptive_rag.executor.TreeRetrievalGenerator", Generator)
    state = executor.execute(make_state(), {"dimensions": {"examples": []}})
    assert state.answer == "two years"
    assert [item.chunk_id for item in state.citations] == ["c1"]
    assert state.citations[0].score == 0.9


def test_openai_embedding_uses_index_profile_endpoint_and_model(monkeypatch):
    from backend.app.bootstrap.settings import Settings
    from backend.app.infrastructure import container

    captured = {}

    class Embedding:
        def __init__(self, **kwargs):
            captured.update(kwargs)

    monkeypatch.setattr(container, "OpenAIEmbedding", Embedding)
    profile = SimpleNamespace(config={
        "embedding_backend": "openai",
        "embedding_base_url": "https://embedding.example.com/v1",
        "embedding_model": "BAAI/bge-m3",
        "embedding_dimensions": 1024,
    })
    container.create_embedding(Settings(), profile, {"embedding_api_key": "test-secret"})
    assert captured == {
        "api_key": "test-secret",
        "base_url": "https://embedding.example.com/v1",
        "model": "BAAI/bge-m3",
        "dimensions": 1024,
    }


def test_openai_embedding_rejects_dimension_mismatch_without_network():
    from backend.app.infrastructure.embeddings import OpenAIEmbedding

    embedding = OpenAIEmbedding.__new__(OpenAIEmbedding)
    embedding.model = "BAAI/bge-m3"
    embedding.dimensions = 1024
    embedding._client = SimpleNamespace(
        embeddings=SimpleNamespace(
            create=lambda **_kwargs: SimpleNamespace(
                data=[SimpleNamespace(index=0, embedding=[0.1, 0.2])]
            )
        )
    )
    with pytest.raises(ValueError, match="维度不匹配"):
        embedding.embed_texts(["text"])


def test_dimension_prediction_contains_examples_and_invalid_output_falls_back_to_bm25():
    class InvalidModel:
        def __init__(self):
            self.prompt = ""

        def generate(self, inputs, **_kwargs):
            self.prompt = inputs[0]
            return GenerationOutput(["not-json"], [None])

    model = InvalidModel()
    predictor = DimensionPredictor(
        model,
        {
            "num_shots": 1,
            "max_retries": 2,
            "examples": [{"question": "领域示例", "dimensions": {"precision": "high"}}],
        },
    )
    dimensions, trace = predictor.predict("测试问题")
    assert all(value == "low" for value in dimensions.values())
    assert trace["success"] is False and trace["attempts"] == 2
    assert "领域示例" in model.prompt and '"precision": "high"' in model.prompt
    assert apply_rules(dimensions) == BM25_RETRIEVAL


def test_persistent_bm25_is_real_ranked_index_and_scope_aware(tmp_path):
    path = tmp_path / "bm25.json"
    index = PersistentBm25Index(str(path))
    index.replace_index(
        "idx",
        [
            {"chunk_id": "c1", "document_version_id": "v1", "text": "设备保修期为两年，保修范围包括主板"},
            {"chunk_id": "c2", "document_version_id": "v2", "text": "密码有效期为九十天"},
        ],
    )
    assert path.exists()
    restored = PersistentBm25Index(str(path))
    hits = restored.search("保修期", ["idx"], ["v1"], 10)
    assert [item["chunk_id"] for item in hits] == ["c1"]
    assert hits[0]["score"] > 0
    assert restored.search("密码", ["idx"], ["v1"], 10) == []


class ScriptedTreeModel:
    def __init__(self):
        self.calls = []
        self.action_prompts = 0
        self.subanswer_prompts = 0

    def generate(self, inputs: Sequence[str], **kwargs):
        system = kwargs.get("system_prompt", "")
        n = kwargs.get("num_return_sequences", 1)
        self.calls.append((list(inputs), kwargs))
        if system == USEFUL_SYSTEM_PROMPT:
            return GenerationOutput(["Yes"] * len(inputs), [None] * len(inputs))
        if system != TREE_SYSTEM_PROMPT:
            raise AssertionError(system)
        if "Generate only the next sub-question" in inputs[0]:
            self.action_prompts += 1
            if self.action_prompts > 1:
                text = "Now we can answer the question: 设备保修期是多久？"
            else:
                text = "设备保修条款在哪里？"
            return GenerationOutput([text] * n, [None] * n)
        self.subanswer_prompts += 1
        if self.subanswer_prompts > 1:
            return GenerationOutput(["The answer is two years."] * len(inputs), [None] * len(inputs))
        return GenerationOutput(["The answer is warranty clause."] * len(inputs), [None] * len(inputs))


class AlwaysEntailment:
    def classify(self, _premise, _hypothesis):
        return "Entailment"


def test_tree_executes_subquestions_confidence_rewards_and_terminal_path():
    model = ScriptedTreeModel()
    evidence = [Evidence("c1", "d1", "v1", "manual", "设备保修期为两年", 2.0)]
    generator = TreeRetrievalGenerator(model, FixedReranker(), AlwaysEntailment(), {"seed": 42})
    answer, trace = generator.generate("设备保修期是多久？", evidence)
    assert answer == "two years"
    assert model.action_prompts == 2
    assert model.subanswer_prompts == 2  # early stop after two consistent samples per step
    steps = [item for item in trace["trace"] if item["kind"] == "step"]
    assert len(steps) == 2
    assert all(item["confidence"] == 1.0 for item in steps)
    assert all(len(item["samples"]) == 2 for item in steps)
    assert steps[-1]["reward"] == pytest.approx(0.9**0.5)
    subanswer_calls = [
        call for call in model.calls
        if call[1].get("system_prompt") == TREE_SYSTEM_PROMPT
        and "Generate only the next sub-question" not in call[0][0]
    ]
    assert all(len(call[0]) == 2 and len(set(call[0])) == 1 for call in subanswer_calls)
    assert trace["terminal_path"][-1]["terminal"] is True
    assert len([item for item in trace["trace"] if item["kind"] == "iteration"]) == 2
    assert trace["rerank_calls"] >= 4
    assert trace["entailment_calls"] >= 4


def test_tree_confidence_sampling_reaches_six_on_tied_answers():
    class TiedAnswerModel:
        def generate(self, inputs: Sequence[str], **_kwargs):
            return GenerationOutput(
                ["The answer is first." if index % 2 == 0 else "The answer is second." for index in range(len(inputs))],
                [None] * len(inputs),
            )

    world = TreeWorldModel(
        TiedAnswerModel(),
        SortedReranker(FixedReranker()),
        n_confidence=6,
        batch_size=2,
        early_stop_base=2,
        early_stop_threshold=0.5,
    )
    world.question = "original"
    evidence = [Evidence("c1", "d1", "v1", "manual", "text", 1.0)]
    state, aux, trace = world.step([], "sub-question", ["sub-question"], evidence)
    assert len(trace["samples"]) == 6
    assert trace["answer_counts"] == {"first": 3, "second": 3}
    assert aux["confidence"] == 0.5
    assert state[-1].confidence == 0.5
    assert world.reranker.calls == 3


def test_depth_limit_forces_single_zero_temperature_overall_action():
    model = ScriptedTreeModel()
    config = TreeSearchConfig(model, SortedReranker(FixedReranker()), AlwaysEntailment(), depth_limit=3)
    config.question = "original"
    state = [SubResult("q1", "a1", 1.0), SubResult("q2", "a2", 1.0)]
    evidence = [Evidence("c1", "d1", "v1", "manual", "text", 1.0)]
    actions, trace = config.get_actions(state, evidence)
    assert trace["at_depth_limit"] is True
    assert len(actions) == 1
    assert next(iter(actions)).startswith("Now we can answer")
    action_calls = [call for call in model.calls if "Generate only the next sub-question" in call[0][0]]
    assert action_calls[-1][1]["num_return_sequences"] == 1
    assert action_calls[-1][1]["temperature"] == 0.0


def test_composite_stage_satisfies_workflow_capabilities():
    registry = PluginRegistry()
    registry.register_stage(AdaptiveRagStage(SimpleNamespace()))
    validate_workflow({"stages": [{"type": "workflow.adaptive_rag", "config": {}}]}, registry)


def test_api_adapter_preserves_sample_order_without_logprobs():
    model = FakeChatModel({"commonsense": "high"})
    api = ApiLanguageModel(model)
    output = api.generate(["p1", "p2"], num_return_sequences=2, output_log_probs=True)
    assert output.text == ["The answer is direct."] * 4
    assert output.log_prob == [None] * 4
    assert len(model.prompts) == 4
    assert [prompt for _system, prompt in model.prompts] == ["p1", "p1", "p2", "p2"]


def test_openai_logprob_fallback_is_explicit_and_counted():
    class Completions:
        def __init__(self):
            self.requests = []

        def create(self, **request):
            self.requests.append(request)
            if request.get("logprobs"):
                raise TypeError("unsupported logprobs")
            return SimpleNamespace(
                choices=[SimpleNamespace(message=SimpleNamespace(content="The answer is api."), logprobs=None)],
                usage=SimpleNamespace(prompt_tokens=5, completion_tokens=4),
            )

    completions = Completions()
    client = SimpleNamespace(chat=SimpleNamespace(completions=completions))
    from backend.app.infrastructure.models import ChatModelAdapter
    model = ChatModelAdapter(SimpleNamespace(client=client, model="test-model"))
    api = ApiLanguageModel(model)
    output = api.generate(["question"], output_log_probs=True)
    assert output.text == ["The answer is api."]
    assert output.log_prob == [None]
    assert api.supports_logprobs is False
    assert api.total_api_calls == 2
    assert len(completions.requests) == 2
    assert "logprobs" not in completions.requests[-1]


def test_platform_builds_dense_index_and_executes_composite_workflow(platform_client):
    client = platform_client
    kb = client.post("/api/v1/knowledge-bases", json={"name": "领域手册"})
    kb_id = kb.json()["id"]
    uploaded = client.post(
        f"/api/v1/knowledge-bases/{kb_id}/documents",
        files=[("files", ("manual.txt", "设备标准保修期为两年。电池保修一年。".encode(), "text/plain"))],
    )
    assert uploaded.status_code == 202
    built = client.post(f"/api/v1/knowledge-bases/{kb_id}/index-builds", json={"auto_activate": True})
    assert built.status_code == 202
    profile = client.post(
        "/api/v1/config-profiles",
        json={
            "profile_type": "workflow",
            "name": "adaptive_rag_domain_test",
            "activate": True,
            "config": {
                "workflow_name": "adaptive_rag_domain_test",
                "stages": [{
                    "type": "workflow.adaptive_rag",
                    "config": {
                        "retrieval_count": 10,
                        "minimum_dense_score": 0.0,
                        "minimum_evidence_score": 0.0,
                        "allow_lexical_fallback": True,
                        "dimensions": {"examples": [], "max_retries": 1},
                    },
                }],
            },
        },
    )
    assert profile.status_code == 201, profile.text
    response = client.post(
        "/api/v1/chat/runs",
        json={"question": "设备标准保修期是多久？", "scope": {"knowledge_base_ids": [kb_id]}},
    )
    assert response.status_code == 202, response.text
    run = client.get(f"/api/v1/chat/runs/{response.json()['id']}").json()
    assert run["status"] == "succeeded"
    assert run["citations"] and run["citations"][0]["document_name"] == "manual.txt"
    events = client.get(f"/api/v1/chat/runs/{run['id']}/events", headers={"Last-Event-ID": "0"}).text
    assert '"route": "BM25-Retrieval"' in events
    assert "event: retrieval.completed" in events
    assert '"stage": "generation.answer"' not in events


def test_domain_evaluation_and_paired_statistics():
    from backend.app.adaptive_rag.evaluation import (
        evaluate_domain_records,
        paired_accuracy_comparison,
    )

    a = [{
        "prediction": "two years",
        "answers": ["two years"],
        "retrieval_type": "BM25-Retrieval",
        "gold_route": "BM25-Retrieval",
        "predicted_dimensions": {"precision": "high"},
        "gold_dimensions": {"precision": "high"},
        "retrieved_chunk_ids": ["c1"],
        "gold_chunk_ids": ["c1", "c2"],
        "latency_sec": 1.5,
        "usage": {"api_calls": 2},
    }]
    b = [{**a[0], "prediction": "unknown"}]
    report = evaluate_domain_records(a)
    assert report["answer_em"] == 100
    assert report["route_accuracy"] == 100
    assert report["dimension_accuracy"]["precision"] == 100
    assert report["evidence_recall_at_10"] == 50
    assert report["api_calls"] == 2
    comparison = paired_accuracy_comparison(a, b, n_boot=100, seed=42)
    assert comparison["difference_a_minus_b"] == 100
    assert comparison["mcnemar"]["a_only"] == 1
    assert comparison["mcnemar"]["p_value"] == 1


def test_domain_evaluation_cli_runs_directly(tmp_path):
    records = [{"prediction": "two years", "answers": ["two years"], "usage": {"api_calls": 2}}]
    source = tmp_path / "records.json"
    output = tmp_path / "report.json"
    source.write_text(json.dumps(records), encoding="utf-8")
    script = Path(__file__).resolve().parents[2] / "scripts" / "evaluate_adaptive_rag_domain.py"
    subprocess.run(
        [sys.executable, str(script), str(source), "--bootstrap", "10", "--out", str(output)],
        check=True,
        capture_output=True,
        text=True,
    )
    report = json.loads(output.read_text(encoding="utf-8"))
    assert report["evaluation"]["answer_em"] == 100
    assert report["evaluation"]["api_calls"] == 2

def test_adaptive_production_adapters_do_not_pierce_model_or_duplicate_scope_resolution():
    executor_source = Path("backend/app/adaptive_rag/executor.py").read_text(encoding="utf-8")
    model_source = Path("backend/app/adaptive_rag/api_language_model.py").read_text(encoding="utf-8")
    retrieval_source = Path("backend/app/adaptive_rag/retrieval.py").read_text(encoding="utf-8")
    assert ".client" not in model_source
    assert "self.model.model" not in model_source
    assert "DomainDenseRetriever._scope" not in executor_source
    assert "class LegacyDomainDenseRetriever" in retrieval_source
    assert "class DomainDenseRetriever" in retrieval_source


def test_tree_without_terminal_evidence_does_not_backfill_citations(monkeypatch):
    executor, _chat, index = make_executor({
        "commonsense": "low", "temporal": "high", "specificity": "high",
        "precision": "high", "ambiguity": "high",
    })
    index.hits = [{"chunk_id": "c1", "score": 3.2}, {"chunk_id": "c2", "score": 2.1}]

    class Generator:
        def __init__(self, *_args, **_kwargs):
            pass

        def generate(self, _question, _candidates):
            return "two years", {"terminal_path": [], "used_evidence_ids": ()}

    monkeypatch.setattr("backend.app.adaptive_rag.executor.TreeRetrievalGenerator", Generator)
    state = executor.execute(make_state(), {"dimensions": {"examples": []}})
    assert state.answer == "two years"
    assert state.citations == []
    assert state.evidence == []
