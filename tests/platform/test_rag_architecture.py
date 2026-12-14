from __future__ import annotations

import ast
from pathlib import Path

ROOT = Path(__file__).parents[2]
RAG = ROOT / "backend/app/rag"
FORBIDDEN = {
    "backend.app.api", "backend.app.application", "backend.app.infrastructure",
    "backend.app.bootstrap", "backend.app.adaptive_rag", "backend.app.plugins",
    "fastapi", "sqlalchemy", "qdrant_client", "openai", "langgraph",
}


def imported_modules(path: Path):
    tree = ast.parse(path.read_text(encoding="utf-8"), filename=str(path))
    for node in ast.walk(tree):
        if isinstance(node, ast.Import):
            yield from (alias.name for alias in node.names)
        elif isinstance(node, ast.ImportFrom) and node.level == 0 and node.module:
            yield node.module


def test_rag_does_not_import_application_or_concrete_sdks():
    violations = []
    for path in RAG.rglob("*.py"):
        for module in imported_modules(path):
            if any(module == item or module.startswith(item + ".") for item in FORBIDDEN):
                violations.append(f"{path.relative_to(ROOT)} -> {module}")
    assert not violations, "\n".join(violations)


def test_rag_does_not_access_concrete_model_internals():
    violations = []
    for path in RAG.rglob("*.py"):
        tree = ast.parse(path.read_text(encoding="utf-8"), filename=str(path))
        for node in ast.walk(tree):
            if isinstance(node, ast.Attribute) and node.attr in {"client", "model"}:
                violations.append(f"{path.relative_to(ROOT)}:{node.lineno} .{node.attr}")
    assert not violations, "\n".join(violations)
