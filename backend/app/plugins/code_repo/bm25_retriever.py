"""代码感知的 BM25 检索器（pilot 最小管线核心，纯 CPU）。

rank_bm25 懒加载：未安装时给出明确安装提示而不是在模块导入期崩溃，
保证插件其余部分（解析、适配器、契约测试）在最小环境下仍可运行。

分词策略与平台 builtin._search_terms 对齐并针对代码加强：
英文标识符按 snake_case/点路径/连字符拆成原子 token，中文取二元组，
使 ``Session.resolve_redirect`` 这类符号能同时命中 session/redirect。
"""

from __future__ import annotations

import re
from dataclasses import dataclass

from .evidence import CodeEvidenceUnit

_TOKEN_PATTERN = re.compile(r"[a-z0-9_]+|[A-Za-z]+|\d+")


def code_tokenize(text: str) -> list[str]:
    lowered = text.lower()
    tokens: list[str] = []
    for raw in re.findall(r"[a-z0-9_.\-]+|[一-鿿]", lowered):
        if re.fullmatch(r"[a-z0-9_.\-]+", raw):
            for atom in re.split(r"[._\-]+", raw):
                if atom:
                    tokens.append(atom)
        else:
            tokens.append(raw)
    # 中文二元组，保留单字兜底。
    chinese = "".join(re.findall(r"[一-鿿]", lowered))
    tokens.extend(chinese[index : index + 2] for index in range(max(0, len(chinese) - 1)))
    return tokens


@dataclass(slots=True)
class Bm25Hit:
    unit: CodeEvidenceUnit
    score: float


class CodeBm25Retriever:
    """在证据单元集合上构建 BM25Okapi 索引，支持来源类型与提交过滤。"""

    def __init__(self, units: list[CodeEvidenceUnit]) -> None:
        try:
            from rank_bm25 import BM25Okapi
        except ImportError as exc:  # pragma: no cover - 环境分支
            raise ImportError(
                "缺少 rank_bm25，请先安装：pip install rank_bm25（纯 CPU、无重依赖）"
            ) from exc
        self.units = units
        self.corpus_tokens = [code_tokenize(unit.text + " " + unit.locator.symbol) for unit in units]
        self.bm25 = BM25Okapi(self.corpus_tokens)

    def search(
        self,
        query: str,
        *,
        top_k: int = 10,
        source_types: set[str] | None = None,
        commit_hash: str | None = None,
        min_score: float | None = None,
    ) -> list[Bm25Hit]:
        scores = self.bm25.get_scores(code_tokenize(query))
        ranked = sorted(
            zip(self.units, scores, strict=True),
            key=lambda pair: pair[1],
            reverse=True,
        )
        hits: list[Bm25Hit] = []
        for unit, score in ranked:
            if min_score is not None and score < min_score:
                continue
            if source_types and unit.source_type.value not in source_types:
                continue
            if commit_hash and unit.locator.commit_hash != commit_hash:
                continue
            hits.append(Bm25Hit(unit=unit, score=float(score)))
            if len(hits) >= top_k:
                break
        return hits
