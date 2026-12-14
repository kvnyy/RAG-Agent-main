"""Markdown 结构感知切分。

按 ATX 标题（# … ######）切分，保留父级标题链作为 section 定位；
表格（| … |）与代码围栏（```）整块保留，不从中间切断。
项目原有文档与 OpenWiki 生成 Wiki 共用本切分器。
"""

from __future__ import annotations

from collections.abc import Callable
from dataclasses import dataclass

_MAX_CHARS = 1800


@dataclass(slots=True)
class MarkdownSection:
    title_path: tuple[str, ...]
    body: str
    line_start: int
    line_end: int


def split_markdown(text: str, max_chars: int = _MAX_CHARS) -> list[MarkdownSection]:
    lines = text.splitlines()
    sections: list[MarkdownSection] = []
    heading_stack: list[tuple[int, str]] = []  # (level, title)
    block_start = 0
    block_title_path: tuple[str, ...] = ()

    def flush(end_line: int) -> None:
        body = "\n".join(lines[block_start:end_line]).strip()
        if body:
            sections.append(
                MarkdownSection(
                    title_path=block_title_path,
                    body=body,
                    line_start=block_start + 1,
                    line_end=end_line,
                )
            )

    for index, line in enumerate(lines):
        heading = _atx_heading(line)
        if heading is None:
            continue
        level, title = heading
        flush(index)
        while heading_stack and heading_stack[-1][0] >= level:
            heading_stack.pop()
        heading_stack.append((level, title))
        block_title_path = tuple(item[1] for item in heading_stack)
        block_start = index + 1
    flush(len(lines))

    # 超长章节按段落二次切分，表格与代码围栏不切断。
    return _split_oversized(sections, max_chars)


def _atx_heading(line: str) -> tuple[int, str] | None:
    stripped = line.lstrip()
    if not stripped.startswith("#"):
        return None
    level = len(stripped) - len(stripped.lstrip("#"))
    if level > 6 or level == len(stripped):
        return None
    if stripped[level] != " ":
        return None
    return level, stripped[level + 1 :].strip()


def _split_oversized(sections: list[MarkdownSection], max_chars: int) -> list[MarkdownSection]:
    if all(len(item.body) <= max_chars for item in sections):
        return sections
    result: list[MarkdownSection] = []
    for section in sections:
        if len(section.body) <= max_chars:
            result.append(section)
            continue
        for part_no, chunk in enumerate(_split_guarded(section.body, max_chars)):
            result.append(
                MarkdownSection(
                    title_path=(*section.title_path, f"part-{part_no + 1}"),
                    body=chunk,
                    line_start=section.line_start,
                    line_end=section.line_end,
                )
            )
    return result


def _split_guarded(body: str, max_chars: int) -> list[str]:
    """按空行分段，累计超限即切块；围栏与表格行视为不可分割块。"""
    chunks: list[str] = []
    buffer: list[str] = []
    current = 0
    in_fence = False
    for line in body.splitlines():
        if line.lstrip().startswith("```"):
            in_fence = not in_fence
        protected = in_fence or line.lstrip().startswith("|")
        if current + len(line) + 1 > max_chars and buffer and not protected:
            chunks.append("\n".join(buffer).strip())
            buffer, current = [], 0
        buffer.append(line)
        current += len(line) + 1
    if buffer:
        chunks.append("\n".join(buffer).strip())
    return [chunk for chunk in chunks if chunk]


def parse_with(parser: Callable[[str], list[MarkdownSection]], text: str) -> list[MarkdownSection]:
    """供测试注入解析函数的薄包装。"""
    return parser(text)
