"""Python 源码结构感知解析（标准库 ast，零额外依赖）。

按模块、类、函数切分证据单元，固化文件路径、符号名与起止行号；
固定提交上的源码视为代码事实的已核验来源（status=VERIFIED）。
解析失败的文件退回整文件单元，不阻断知识库构建。
"""

from __future__ import annotations

import ast

from ..evidence import CodeEvidenceUnit, CodeLocator, SourceType, UnitStatus

_DOC_EXTENSIONS = (".md", ".markdown", ".rst", ".txt")
_CODE_EXTENSIONS = (".py",)
_SKIP_DIRS = {".git", "__pycache__", ".venv", "venv", "node_modules", ".idea", ".pytest_cache"}


def parse_python_file(
    text: str,
    *,
    repo: str,
    commit_hash: str,
    relative_path: str,
    scope: str,
) -> list[CodeEvidenceUnit]:
    locator_base = dict(repo=repo, commit_hash=commit_hash, path=relative_path)
    try:
        tree = ast.parse(text)
    except SyntaxError:
        return [
            CodeEvidenceUnit(
                text=text,
                source_type=SourceType.SOURCE_CODE,
                scope=scope,
                version={"commit": commit_hash},
                locator=CodeLocator(**locator_base),
                status=UnitStatus.PENDING,
                metadata={"parse_note": "ast_parse_failed_full_file"},
            )
        ]

    lines = text.splitlines()
    units: list[CodeEvidenceUnit] = []
    module_doc = ast.get_docstring(tree)
    if module_doc:
        end_line = tree.body[0].end_lineno or tree.body[0].lineno
        units.append(
            _unit(
                "\n".join(lines[:end_line]),
                symbol="<module docstring>",
                line_start=1,
                line_end=end_line,
                locator_base=locator_base,
                scope=scope,
                commit_hash=commit_hash,
                headings=(relative_path,),
            )
        )

    for node in tree.body:
        if isinstance(node, ast.ClassDef):
            units.extend(_parse_class(node, lines, locator_base, scope, commit_hash, relative_path))
        elif isinstance(node, (ast.FunctionDef, ast.AsyncFunctionDef)):
            units.append(
                _unit_from_node(
                    node, lines, locator_base, scope, commit_hash, (relative_path,)
                )
            )
        elif not (node is tree.body[0] and module_doc):
            # Startup guards, imports and module constants are often the actual configuration entry points.
            units.append(_unit(
                _slice(lines, node.lineno, node.end_lineno or node.lineno),
                symbol=f"<module:{type(node).__name__}>",
                line_start=node.lineno, line_end=node.end_lineno or node.lineno,
                locator_base=locator_base, scope=scope, commit_hash=commit_hash, headings=(relative_path,),
            ))
    return units


def _parse_class(
    node: ast.ClassDef,
    lines: list[str],
    locator_base: dict,
    scope: str,
    commit_hash: str,
    relative_path: str,
) -> list[CodeEvidenceUnit]:
    headings = (relative_path, f"class {node.name}")
    start = min([node.lineno, *(item.lineno for item in node.decorator_list)])
    units = [
        _unit(
            _slice(lines, start, node.end_lineno or node.lineno),
            symbol=f"class {node.name}",
            line_start=start,
            line_end=node.end_lineno or node.lineno,
            locator_base=locator_base,
            scope=scope,
            commit_hash=commit_hash,
            headings=headings,
        )
    ]
    for child in node.body:
        if isinstance(child, (ast.FunctionDef, ast.AsyncFunctionDef)):
            units.append(
                _unit_from_node(
                    child,
                    lines,
                    locator_base,
                    scope,
                    commit_hash,
                    headings,
                    class_name=node.name,
                )
            )
    return units


def _unit_from_node(
    node: ast.FunctionDef | ast.AsyncFunctionDef,
    lines: list[str],
    locator_base: dict,
    scope: str,
    commit_hash: str,
    headings: tuple[str, ...],
    class_name: str | None = None,
) -> CodeEvidenceUnit:
    prefix = "async def" if isinstance(node, ast.AsyncFunctionDef) else "def"
    symbol = f"{class_name}.{node.name}" if class_name else node.name
    start = min([node.lineno, *(item.lineno for item in node.decorator_list)])
    return _unit(
        _slice(lines, start, node.end_lineno or node.lineno),
        symbol=f"{prefix} {symbol}",
        line_start=start,
        line_end=node.end_lineno or node.lineno,
        locator_base=locator_base,
        scope=scope,
        commit_hash=commit_hash,
        headings=(*headings, symbol),
    )


def _unit(
    text: str,
    *,
    symbol: str,
    line_start: int,
    line_end: int,
    locator_base: dict,
    scope: str,
    commit_hash: str,
    headings: tuple[str, ...],
) -> CodeEvidenceUnit:
    return CodeEvidenceUnit(
        text=text.strip(),
        source_type=SourceType.SOURCE_CODE,
        scope=scope,
        version={"commit": commit_hash},
        locator=CodeLocator(
            **locator_base,
            symbol=symbol,
            line_start=line_start,
            line_end=line_end,
        ),
        status=UnitStatus.VERIFIED,
        parent_headings=headings,
    )


def _slice(lines: list[str], start: int, end: int) -> str:
    return "\n".join(lines[start - 1 : end])
