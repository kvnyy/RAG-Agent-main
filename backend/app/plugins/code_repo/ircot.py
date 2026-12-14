"""代码实体驱动的 IRCoT 适配与无参考答案停止准则（开题 RQ3/H3）骨架。

复用 IRCoT“推理—检索交替”框架（非本文首创），三项代码场景适配：
1. 从当前证据抽取函数/类/模块/配置项作为后续查询线索；
2. 记录已访问文件与符号做访问去重；
3. 在线停止：待补全关系队列清空、连续轮次边际收益为零、调用图闭合，
   并以最大轮数与调用预算硬兜底。

检索器与聊天模型均依赖注入，离线测试可传入假实现，不需要 API。
"""

from __future__ import annotations

import re
from collections.abc import Callable
from dataclasses import dataclass, field

from .bm25_retriever import Bm25Hit
from .evidence import CodeEvidenceUnit

_ENTITY_PATTERN = re.compile(r"\b(?:def|class)\s+([A-Za-z_]\w*)|\b([A-Za-z_]\w*(?:\.[A-Za-z_]\w*)+)\b")


@dataclass(slots=True)
class IrcotStep:
    round_index: int
    query: str
    new_unit_ids: list[str]
    visited_files: list[str]
    stop_signal: str = ""


@dataclass(slots=True)
class IrcotResult:
    evidence: list[CodeEvidenceUnit]
    steps: list[IrcotStep]
    stop_signal: str
    retrieval_calls: int


@dataclass(slots=True)
class IrcotConfig:
    max_rounds: int = 5
    max_retrieval_calls: int = 12
    top_k: int = 8
    patience: int = 2  # 连续多少轮零边际收益后停止


@dataclass(slots=True)
class IrcotController:
    """检索器签名：(query, top_k) -> list[Bm25Hit]。"""

    retriever: Callable[[str, int], list[Bm25Hit]]
    config: IrcotConfig = field(default_factory=IrcotConfig)

    def run(self, question: str) -> IrcotResult:
        seen_units: dict[str, CodeEvidenceUnit] = {}
        visited_files: set[str] = set()
        pending_relations: list[str] = [question]
        steps: list[IrcotStep] = []
        no_gain_rounds = 0
        calls = 0
        stop_signal = "budget_exhausted"

        for round_index in range(1, self.config.max_rounds + 1):
            if not pending_relations:
                stop_signal = "relation_queue_empty"
                break
            if calls >= self.config.max_retrieval_calls:
                stop_signal = "retrieval_budget_reached"
                break

            query = pending_relations.pop(0)
            hits = self.retriever(query, self.config.top_k)
            calls += 1
            new_ids: list[str] = []
            next_entities: list[str] = []
            for hit in hits:
                unit = hit.unit
                if unit.unit_id in seen_units:
                    continue  # 访问去重：同一证据单元不重复进入上下文。
                seen_units[unit.unit_id] = unit
                new_ids.append(unit.unit_id)
                if unit.locator.path:
                    visited_files.add(unit.locator.path)
                for entity in extract_code_entities(unit.text):
                    if entity not in visited_files and entity not in pending_relations:
                        next_entities.append(entity)

            if new_ids:
                no_gain_rounds = 0
            else:
                no_gain_rounds += 1
                stop_signal = "zero_marginal_gain"

            step = IrcotStep(
                round_index=round_index,
                query=query,
                new_unit_ids=new_ids,
                visited_files=sorted(visited_files),
            )
            steps.append(step)

            # 在线停止信号：边际收益连续为零。
            if no_gain_rounds >= self.config.patience:
                stop_signal = "zero_marginal_gain_streak"
                break
            # 待补全关系队列：只保留尚未访问的实体线索。
            pending_relations.extend(dict.fromkeys(next_entities))
            if not pending_relations:
                stop_signal = "call_graph_closed"
                break

        return IrcotResult(
            evidence=list(seen_units.values()),
            steps=steps,
            stop_signal=stop_signal,
            retrieval_calls=calls,
        )


def extract_code_entities(text: str) -> list[str]:
    """从证据文本抽取函数/类/点路径实体，作为下一轮查询线索。"""
    entities: dict[str, None] = {}
    for match in _ENTITY_PATTERN.finditer(text):
        entity = match.group(1) or match.group(2)
        if entity and not entity[0].isdigit():
            entities.setdefault(entity, None)
    return list(entities)
