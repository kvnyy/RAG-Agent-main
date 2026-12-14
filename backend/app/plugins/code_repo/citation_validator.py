"""引用回链校验（开题难点三）。

生成阶段只允许引用实际进入上下文的证据单元；本模块在生成后用脚本
回链校验每个引用的路径、行号区间与提交是否真实存在，行号级校验
不通过时按开题退路降级为文件/章节级引用，不输出无法回链的精确行号。
"""

from __future__ import annotations

import os
import re
from dataclasses import dataclass, field

from .evidence import CodeEvidenceUnit

_CITATION_PATTERN = re.compile(r"\[(\d+)\]")


@dataclass(slots=True)
class CitationCheck:
    index: int
    resolvable: bool
    line_level: bool
    backlink_ok: bool
    locator: str
    problem: str = ""


@dataclass(slots=True)
class CitationReport:
    checks: list[CitationCheck] = field(default_factory=list)
    unbound_markers: list[int] = field(default_factory=list)

    @property
    def all_resolvable(self) -> bool:
        return not self.unbound_markers and all(item.resolvable for item in self.checks)


def validate_answer_citations(
    answer: str,
    used_units: list[CodeEvidenceUnit],
    *,
    repo_root: str | None = None,
) -> CitationReport:
    report = CitationReport()
    markers = {int(mark) for mark in _CITATION_PATTERN.findall(answer)}
    for index in sorted(markers):
        if index < 1 or index > len(used_units):
            report.unbound_markers.append(index)
            continue
        unit = used_units[index - 1]
        check = CitationCheck(
            index=index,
            resolvable=True,
            line_level=unit.locator.line_start is not None,
            backlink_ok=True,
            locator=unit.locator.citation_string(),
        )
        if repo_root and unit.locator.path and unit.locator.line_start is not None:
            check.backlink_ok, problem = _check_file_lines(unit, repo_root)
            check.problem = problem
        report.checks.append(check)
    return report


def _check_file_lines(unit: CodeEvidenceUnit, repo_root: str) -> tuple[bool, str]:
    absolute = os.path.join(repo_root, unit.locator.path)
    if not os.path.isfile(absolute):
        return False, "文件在固定提交仓库中不存在"
    with open(absolute, encoding="utf-8", errors="replace") as handle:
        line_count = sum(1 for _ in handle)
    end = unit.locator.line_end or unit.locator.line_start
    if end > line_count:
        return False, f"行号区间超出文件实际行数（{line_count}）"
    return True, ""


def downgrade_line_citations(answer: str) -> str:
    """退路：行号级证据不可回链时，去掉行号只保留文件级引用的提示标记。"""
    return re.sub(r"#L\d+(?:-L?\d+)?", "", answer)
