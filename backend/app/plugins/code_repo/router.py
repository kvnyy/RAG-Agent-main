"""结构感知查询分析与检索路径路由（开题 RQ1/H1）。

规则先行提取代码结构特征（路径、符号、显式版本、证据跨度、流程顺序），
难以规则化的语义判断留给 LLM 结构化分析（llm_semantic_features 挂点，
第二阶段接入）。仓库专属事实默认必须检索，只有通用会话/能力问题才走
直接回答，对应开题“路由判断的是需要何种证据，而非模型是否知道”。
"""

from __future__ import annotations

import re
from dataclasses import dataclass, field
from typing import Any

from ...domain.models import RagState

_DIRECT_MARKERS = ("你好", "你是谁", "你能做什么", "怎么使用", "hello", "who are you")
_FLOW_MARKERS = ("调用链", "调用关系", "异常传播", "模块依赖", "启动流程", "构建流程", "先", "然后", "流程")
_PATH_PATTERN = re.compile(r"[\w./\-]+\.(?:py|md|rst|txt|cfg|toml|ya?ml|ini)")
_SYMBOL_PATTERN = re.compile(r"\b[A-Za-z_]\w*(?:\.[A-Za-z_]\w*)+\b|\b[A-Za-z_]\w*\s*\(")
_COMMIT_PATTERN = re.compile(r"\b[0-9a-f]{7,40}\b|commit|提交版本|分支|version", re.IGNORECASE)
_ROUTES = ("direct", "single_hop", "multi_hop")


@dataclass(slots=True)
class StructuralQueryFeature:
    has_path: bool = False
    has_symbol: bool = False
    has_version_constraint: bool = False
    evidence_span: str = "single_point"  # single_point / single_file / cross_file
    flow_ordered: bool = False
    repo_specific: bool = True
    general_chat: bool = False
    matched_terms: list[str] = field(default_factory=list)
    semantic_features: dict[str, str] = field(default_factory=dict)


def extract_structural_features(question: str) -> StructuralQueryFeature:
    lowered = question.lower()
    paths = _PATH_PATTERN.findall(question)
    symbols = [match.group(0).rstrip("(").strip() for match in _SYMBOL_PATTERN.finditer(question)]
    flow = any(marker in lowered for marker in _FLOW_MARKERS)
    cross_file = flow or any(marker in lowered for marker in ("跨文件", "调用链", "模块依赖", "异常传播"))
    single_file = bool(paths) or any(marker in lowered for marker in ("这个文件", "该模块", "这个类"))
    feature = StructuralQueryFeature(
        has_path=bool(paths),
        has_symbol=bool(symbols),
        has_version_constraint=bool(_COMMIT_PATTERN.search(question)),
        evidence_span="cross_file" if cross_file else ("single_file" if single_file else "single_point"),
        flow_ordered=flow,
        general_chat=any(marker in lowered for marker in _DIRECT_MARKERS),
        matched_terms=[*paths, *symbols],
    )
    return feature


def route_query(
    feature: StructuralQueryFeature,
    *,
    llm_semantic_features: dict[str, str] | None = None,
) -> tuple[str, str]:
    """返回 (路由, 理由)。路由取值 direct/single_hop/multi_hop。"""
    if llm_semantic_features:
        feature.semantic_features = llm_semantic_features
    if feature.general_chat and not feature.matched_terms:
        return "direct", "通用会话或能力询问，不涉及仓库专属事实"
    if feature.evidence_span == "cross_file" or feature.flow_ordered:
        return "multi_hop", "跨文件/流程性问题，需要 IRCoT 多步检索与停止控制"
    if feature.repo_specific:
        return "single_hop", "仓库专属事实，必须检索固定版本资料后单步作答"
    return "single_hop", "默认保守路由：证据需求不明确时先检索"


class CodeStructuralRouterStage:
    """RagStage 适配：把结构感知路由写回平台 RagState。"""

    name = "code_repo.routing"
    contract_version = "1.0"

    def execute(self, state: RagState, config: dict[str, Any]) -> RagState:
        question = state.rewritten_question or state.request.question
        feature = extract_structural_features(question)
        route, reason = route_query(
            feature,
            llm_semantic_features=config.get("llm_semantic_features"),
        )
        state.query_type = route
        state.route_reason = reason
        state.trace[-1].update(
            {
                "route": route,
                "reason": reason,
                "structural_features": {
                    "has_path": feature.has_path,
                    "has_symbol": feature.has_symbol,
                    "has_version_constraint": feature.has_version_constraint,
                    "evidence_span": feature.evidence_span,
                    "flow_ordered": feature.flow_ordered,
                    "matched_terms": feature.matched_terms,
                },
            }
        )
        return state
