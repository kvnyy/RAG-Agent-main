"""代码—文档证据去噪与融合（开题 RQ2/H2）骨架。

把检索后证据处理具体化为四类关系并分别处置：
- unrelated：语义不相关，过滤；
- duplicate_consistent：重复但一致，合并保留最强定位；
- near_name_distinct：名称相近但实体不同（路径/签名不同），禁止合并；
- version_conflict：不同版本的不一致表述，双方保留并标冲突。

当前为规则骨架，第二阶段在 ``llm_judge_relation`` 挂点接入语义判断；
规则部分只依赖定位元数据，可在无 API 条件下离线运行与测试。
"""

from __future__ import annotations

from dataclasses import dataclass

from .evidence import CodeEvidenceUnit, SourceType, UnitStatus


@dataclass(slots=True)
class FusionResult:
    kept: list[CodeEvidenceUnit]
    merged_groups: list[list[str]]
    conflicts: list[tuple[str, str]]


def normalize_symbol(symbol: str) -> str:
    return symbol.replace("async def", "def").replace("def ", "").strip().lower()


def classify_relation(a: CodeEvidenceUnit, b: CodeEvidenceUnit) -> str:
    """四分类关系判别（规则部分）。

    优先用版本与路径等硬约束：硬约束冲突不会被语义相似度覆盖，
    对应开题“错误合并比漏检更危险”的设计原则。
    """
    if a.locator.commit_hash and b.locator.commit_hash and a.locator.commit_hash != b.locator.commit_hash:
        if normalize_symbol(a.locator.symbol) == normalize_symbol(b.locator.symbol) and a.locator.symbol:
            return "version_conflict"
    same_symbol = normalize_symbol(a.locator.symbol) == normalize_symbol(b.locator.symbol)
    if same_symbol and a.locator.symbol:
        if a.locator.path == b.locator.path and a.source_type == b.source_type:
            return "duplicate_consistent"
        if a.locator.path != b.locator.path:
            return "near_name_distinct"
    if a.text.strip() == b.text.strip() and a.source_type == b.source_type:
        return "duplicate_consistent"
    return "unrelated"


def fuse_evidence(units: list[CodeEvidenceUnit]) -> FusionResult:
    """对检索候选做去重合并与冲突标记，保持原排序的相对顺序。"""
    kept: list[CodeEvidenceUnit] = []
    merged_groups: list[list[str]] = []
    conflicts: list[tuple[str, str]] = []
    for unit in units:
        for index, existing in enumerate(kept):
            relation = classify_relation(existing, unit)
            if relation == "duplicate_consistent":
                merged_groups.append([existing.unit_id, unit.unit_id])
                # 保留行号定位更精确的一方。
                if existing.locator.line_start is None and unit.locator.line_start is not None:
                    kept[index] = unit
                break
            if relation == "version_conflict":
                existing.status = UnitStatus.CONFLICT
                unit.status = UnitStatus.CONFLICT
                conflicts.append((existing.unit_id, unit.unit_id))
            # near_name_distinct 与 unrelated 都保留，不合并。
        else:
            kept.append(unit)
    return FusionResult(kept=kept, merged_groups=merged_groups, conflicts=conflicts)


def llm_judge_relation(a: CodeEvidenceUnit, b: CodeEvidenceUnit) -> str:
    """语义关系判断挂点（第二阶段实现）。

    规则无法判定的近名/相关性争议交给固定版本 API，返回四分类之一；
    未实现前调用方应回退到 classify_relation 的规则结论。
    """
    raise NotImplementedError("第二阶段接入 LLM 语义关系判断")
