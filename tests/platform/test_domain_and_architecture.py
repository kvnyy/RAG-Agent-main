from __future__ import annotations

import ast
from pathlib import Path

from backend.app.domain.documents import SUPPORTED_EXTENSIONS
from backend.app.domain.models import Role, WorkspaceContext
from backend.app.infrastructure.embeddings import HashEmbedding
from backend.app.infrastructure.models import ExtractiveChatModel
from backend.app.infrastructure.parsing import chunk_text
from backend.app.infrastructure.vector import MemoryVectorIndex
from backend.app.plugins.builtin import (
    AdaptiveComplexityClassifierStage,
    QueryRewriteStage,
    RerankStage,
)
from backend.app.plugins.registry import PluginRegistry, run_workflow

ROOT = Path(__file__).resolve().parents[2]
APP = ROOT / "backend" / "app"


def test_role_hierarchy():
    admin = WorkspaceContext("w", "u", Role.WORKSPACE_ADMIN)
    viewer = WorkspaceContext("w", "u", Role.VIEWER)
    assert admin.can(Role.EDITOR)
    assert not viewer.can(Role.EDITOR)
    assert admin.can(Role.WORKSPACE_ADMIN)


def test_chunking_preserves_sections_and_limits_size():
    text = "第一章 总则\n\n第一小节。这里是内容。\n\n" + "补充说明。" * 300
    chunks = chunk_text(text, max_chars=200, overlap=20)
    assert len(chunks) > 2
    assert all(len(item[0]) <= 220 for item in chunks)
    assert any(item[1].startswith("第一章") for item in chunks)


def test_supported_document_formats_cover_plan():
    assert {".pdf", ".docx", ".txt", ".md", ".html", ".csv", ".xlsx"} <= SUPPORTED_EXTENSIONS


def test_memory_vector_hybrid_search_and_scope_filter():
    embedding = HashEmbedding(64)
    index = MemoryVectorIndex(64)
    index.embedding = embedding
    index.ensure_ready()
    index.upsert(
        "idx1",
        [
            {
                "chunk_id": "c1",
                "workspace_id": "w",
                "kb_id": "kb",
                "document_id": "d1",
                "document_version_id": "v1",
                "text": "设备保修期为两年",
                "dense_vector": embedding.embed_query("设备保修期为两年"),
            },
            {
                "chunk_id": "c2",
                "workspace_id": "w",
                "kb_id": "kb",
                "document_id": "d2",
                "document_version_id": "v2",
                "text": "密码有效期为九十天",
                "dense_vector": embedding.embed_query("密码有效期为九十天"),
            },
        ],
    )
    assert index.search("保修期", ["idx1"], ["v1"], 5)[0]["chunk_id"] == "c1"
    assert all(item["chunk_id"] != "c2" for item in index.search("密码", ["idx1"], ["v1"], 5))


def test_memory_vector_persists_across_instances(tmp_path):
    embedding = HashEmbedding(32)
    path = tmp_path / "vectors.json"
    first = MemoryVectorIndex(32, persist_path=str(path))
    first.embedding = embedding
    first.upsert(
        "idx",
        [
            {
                "chunk_id": "chunk",
                "workspace_id": "w",
                "kb_id": "kb",
                "document_id": "d",
                "document_version_id": "v",
                "text": "押金退还期限为七个工作日",
                "dense_vector": embedding.embed_query("押金退还期限为七个工作日"),
            }
        ],
    )
    second = MemoryVectorIndex(32, persist_path=str(path))
    second.embedding = embedding
    hits = second.search("押金退还", ["idx"], ["v"], 5)
    assert hits and hits[0]["chunk_id"] == "chunk"


def test_extractive_model_answers_overview_instead_of_dumping_context():
    context = """[1] fee_shifting.txt
房屋租赁合同

[2] fee_shifting.txt / 第五条 费用承担
1. 租赁期间产生的一切费用均由乙方承担。
2. 乙方退租时，需支付房屋深度清洁费800元、设施折旧费和空气净化费300元。
3. 甲方有权根据实际支出情况调整上述费用标准，乙方不得异议。
"""
    prompt = f"参考内容：\n{context}\n\n问题：这个文档讲了什么？\n\n要求：简明回答。"
    answer = ExtractiveChatModel().generate("你是知识库助手", prompt)
    assert "这是一份与房屋租赁有关的合同材料" in answer
    assert "费用范围过宽" in answer
    assert "引用 [" in answer
    assert answer.strip() != f"根据检索到的资料：\n\n{context.strip()}"


def test_query_rewrite_expands_broad_rental_risk_intent_without_history():
    from backend.app.domain.models import RagRequest, RagState, RunScope

    state = RagState(
        request=RagRequest(
            workspace_id="w",
            user_id="u",
            question="租房有哪些坑？",
            scope=RunScope(knowledge_base_ids=["kb"]),
        ),
        trace=[{}],
    )
    result = QueryRewriteStage(object()).execute(state, {})
    assert result.rewritten_question.startswith("租房有哪些坑？")
    for term in ("产权", "押金", "违约金", "维修", "转租"):
        assert term in result.rewritten_question
    assert result.trace[0]["rewritten"] == result.rewritten_question


def test_extractive_model_turns_broad_rental_question_into_risk_checklist():
    context = """[1] local_rules.txt
第二十九条 网络平台不得为未报送开业信息的机构提供房源发布服务。

[2] problem_contract.txt / 第四条 押金
租赁期满，押金不退。退还金额由甲方单方决定。

[3] fee_shifting.txt / 第六条 费用承担
租赁期间产生的一切费用均由乙方承担。退租时需支付深度清洁费和设施折旧费。
"""
    prompt = f"参考内容：\n{context}\n\n问题：租房有哪些坑？\n\n要求：依据资料回答并引用。"
    answer = ExtractiveChatModel().generate("你是租房合同风险审查助手", prompt)
    assert "租房避坑清单" in answer
    assert "押金返还条件过于苛刻" in answer
    assert "费用范围过宽" in answer
    assert "第二十九条" not in answer
    assert "引用 [2]" in answer and "引用 [3]" in answer


def test_extractive_model_does_not_invent_risks_when_evidence_has_none():
    prompt = """参考内容：
[1] neutral.txt
租赁双方应当按照约定履行义务。

问题：租房有哪些坑？

要求：依据资料回答并引用。"""
    answer = ExtractiveChatModel().generate("你是知识库助手", prompt)
    assert "资料不足" in answer
    assert "租房避坑清单" not in answer


def test_rerank_filters_absolute_and_relative_low_scores():
    from backend.app.domain.models import Evidence, RagRequest, RagState, RunScope

    class FixedReranker:
        def score(self, query, texts):
            return [0.8, 0.3, 0.1][: len(texts)]

    state = RagState(
        request=RagRequest(
            workspace_id="w",
            user_id="u",
            question="押金",
            scope=RunScope(knowledge_base_ids=["kb"]),
        ),
        evidence=[
            Evidence("c1", "d1", "v1", "doc1", "高相关", 0.03),
            Evidence("c2", "d2", "v2", "doc2", "边界", 0.02),
            Evidence("c3", "d3", "v3", "doc3", "低相关", 0.01),
        ],
        trace=[{}],
    )
    result = RerankStage(FixedReranker()).execute(
        state,
        {
            "top_k": 8,
            "minimum_evidence_score": 0.18,
            "relative_score_ratio": 0.55,
        },
    )
    assert [item.chunk_id for item in result.evidence] == ["c1"]


def test_adaptive_rag_classifier_routes_three_ways():
    from backend.app.domain.models import RagRequest, RagState, RunScope

    classifier = AdaptiveComplexityClassifierStage()

    def route(question: str) -> str:
        state = RagState(
            request=RagRequest(
                workspace_id="w",
                user_id="u",
                question=question,
                scope=RunScope(knowledge_base_ids=["kb"]),
            ),
            trace=[{}],
        )
        classifier.execute(state, {"multi_hop_trigger_count": 3})
        return state.query_type

    assert route("你好，你能做什么？") == "direct"
    assert route("押金不退条款有什么风险？") == "single_hop"
    assert route("请分别比较 A 文件和 B 文件的押金条款差异，然后说明依据") == "multi_hop"


class _EndStage:
    contract_version = "1.0"

    def __init__(self, name: str = "test.end"):
        self.name = name

    def execute(self, state, config):
        if config.get("answer"):
            state.answer = config["answer"]
        return state


def test_plugin_can_be_added_without_core_changes(platform_client):
    del platform_client
    registry = PluginRegistry()
    for stage_name in (
        "retrieval.hybrid",
        "ranking.rerank",
        "context.assemble",
        "generation.answer",
        "validation.citation",
    ):
        registry.register_stage(_EndStage(stage_name))
    definition = {
        "stages": [
            {"type": "retrieval.hybrid", "config": {}},
            {"type": "ranking.rerank", "config": {}},
            {"type": "context.assemble", "config": {}},
            {"type": "generation.answer", "config": {"answer": "ok"}},
            {"type": "validation.citation", "config": {}},
        ]
    }

    from backend.app.domain.models import RagRequest, RagState, RunScope

    state = RagState(
        request=RagRequest(
            workspace_id="w",
            user_id="u",
            question="q",
            scope=RunScope(knowledge_base_ids=["kb"]),
        )
    )
    result = run_workflow(definition, state, registry)
    assert result.answer == "ok"


def test_domain_and_application_layers_do_not_import_infrastructure():
    forbidden = {
        "fastapi",
        "sqlalchemy",
        "qdrant_client",
        "langgraph",
        "openai",
        "backend.app.infrastructure",
    }
    violations = []
    for layer in ("domain", "application"):
        for path in (APP / layer).rglob("*.py"):
            tree = ast.parse(path.read_text(encoding="utf-8"))
            for node in ast.walk(tree):
                if isinstance(node, ast.Import):
                    for alias in node.names:
                        if alias.name in forbidden:
                            violations.append((path, alias.name))
                elif isinstance(node, ast.ImportFrom) and node.module:
                    if node.module in forbidden or any(
                        node.module.startswith(item + ".") for item in forbidden
                    ):
                        violations.append((path, node.module))
    assert not violations


def test_core_layers_are_domain_neutral():
    terms = ("租房", "押金", "甲醛", "合同", "legal_lease")
    violations = []
    for layer in ("domain", "application"):
        for path in (APP / layer).rglob("*.py"):
            content = path.read_text(encoding="utf-8")
            for term in terms:
                if term in content:
                    violations.append((path.name, term))
    assert not violations
