"""Build one RQ1 dataset file from an authoring file."""

from __future__ import annotations

import json
from collections import Counter
from hashlib import sha256
from pathlib import Path

from .corpus import corpus_from_entries
from .evidence import Role

ROUTES = {"direct", "single_hop", "multi_hop"}
SUPPORTED_FORMATS = {"c", "markdown", "text", "docx"}
SUFFIX_FORMATS = {".c": "c", ".h": "c", ".md": "markdown", ".txt": "text", ".docx": "docx"}


def _write_json(path: Path, value) -> None:
    path.write_text(json.dumps(value, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")


def _source_format(source: dict, path: Path) -> str:
    fmt = source.get("format") or SUFFIX_FORMATS.get(path.suffix.casefold())
    if fmt not in SUPPORTED_FORMATS:
        raise ValueError(f"Unsupported source format: {source.get('format') or path.suffix}")
    return fmt


def _normalize_sources(source_root: Path, raw_sources: list[dict]) -> list[dict]:
    files, ids, paths = [], set(), set()
    for source in raw_sources:
        if not {"id", "path", "role"} <= source.keys():
            raise ValueError("Each source requires id/path/role")
        path = source["path"]
        relative = Path(path)
        if relative.is_absolute() or any(part in {"", ".", ".."} for part in relative.parts):
            raise ValueError("Expected relative source path")
        if source["id"] in ids or path.casefold() in paths:
            raise ValueError("Duplicate source id or path")
        ids.add(source["id"])
        paths.add(path.casefold())
        fmt = _source_format(source, relative)
        role = Role(source["role"])
        if (fmt == "c") != (role == Role.CODE):
            raise ValueError("Only code role may use c format, and code role must use c format")
        origin = (source_root / relative).resolve(strict=True)
        if not origin.is_relative_to(source_root) or not origin.is_file():
            raise ValueError("Source must resolve inside source root")
        entry = {
            "id": source["id"],
            "path": relative.as_posix(),
            "role": source["role"],
            "format": fmt,
            "revision": source.get("revision", "1"),
            "sha256": sha256(origin.read_bytes()).hexdigest(),
        }
        for key in ("release", "encoding", "conditions"):
            if key in source:
                entry[key] = source[key]
        files.append(entry)
    return files


def _normalize_questions(raw_questions: list[dict]) -> tuple[list[dict], list[dict], dict]:
    questions, gold_questions, qids = [], [], set()
    routes, roles_seen = Counter(), Counter()
    for row in raw_questions:
        if not {"qid", "question", "route_gold"} <= row.keys():
            raise ValueError("Each question requires qid/question/route_gold")
        if row["qid"] in qids:
            raise ValueError("Duplicate RQ1 qid")
        qids.add(row["qid"])
        route = row["route_gold"]
        if route not in ROUTES:
            raise ValueError("route_gold must be direct, single_hop, or multi_hop")
        roles = row.get("roles", [])
        groups = row.get("groups", [])
        if not isinstance(roles, list) or not all(isinstance(r, str) for r in roles):
            raise ValueError("roles must be a list of role strings")
        parsed_roles = [Role(r) for r in roles]
        if len(set(parsed_roles)) != len(parsed_roles):
            raise ValueError("Duplicate required roles are not allowed")
        if route == "direct" and (parsed_roles or groups):
            raise ValueError("direct questions cannot require corpus roles or evidence groups")
        if route != "direct" and not parsed_roles and not groups:
            raise ValueError("retrieval questions require at least one role or evidence group")
        routes[route] += 1
        roles_seen.update(roles)
        questions.append({"qid": row["qid"], "question": row["question"]})
        gold_questions.append({
            "qid": row["qid"],
            "route_gold": route,
            "needs_retrieval": route != "direct",
            "roles": roles,
            "groups": groups,
        })
    summary = {
        "questions": len(questions),
        "routes": dict(sorted(routes.items())),
        "required_roles": dict(sorted(roles_seen.items())),
    }
    return questions, gold_questions, summary


def _validate_groups(groups: list, evidence) -> None:
    by_source = {}
    for item in evidence:
        by_source.setdefault((item.source_id, item.unit), []).append(item)
    for group in groups:
        if not isinstance(group, list) or not group:
            raise ValueError("Each evidence group must be nonempty")
        for loc in group:
            if not isinstance(loc, dict) or set(loc) != {"source_id", "unit", "start", "end"}:
                raise ValueError("Gold location must contain source_id/unit/start/end only")
            if loc["unit"] not in {"line", "paragraph"} or type(loc["start"]) is not int or type(loc["end"]) is not int:
                raise ValueError("Invalid gold evidence coordinate type")
            if not 1 <= loc["start"] <= loc["end"]:
                raise ValueError("Invalid gold evidence coordinate range")
            candidates = by_source.get((loc["source_id"], loc["unit"]), ())
            spans = sorted((item.start, item.end) for item in candidates)
            cursor = loc["start"]
            covered = False
            for start, end in spans:
                if start <= cursor <= end:
                    cursor = end + 1
                if cursor > loc["end"]:
                    covered = True
                    break
            if not covered:
                raise ValueError(f"Gold coordinate is not covered by corpus: {loc}")


def build(source_root: Path, authoring_path: Path, output: Path) -> dict:
    """Write one dataset.json containing sources, questions and gold."""
    source_root = source_root.resolve(strict=True)
    authoring = json.loads(authoring_path.read_text(encoding="utf-8"))
    snapshot = authoring_path.stem
    files = _normalize_sources(source_root, authoring["sources"])
    corpus = corpus_from_entries(source_root, snapshot, files)
    questions, gold_questions, summary = _normalize_questions(authoring["questions"])
    for row in gold_questions:
        _validate_groups(row["groups"], corpus.evidence)
    questions_sha = sha256(_json_bytes(questions)).hexdigest()
    dataset = {
        "snapshot": snapshot,
        "source_root": str(source_root),
        "files": files,
        "questions": questions,
        "gold": gold_questions,
        "questions_sha256": questions_sha,
    }
    output.mkdir(parents=True, exist_ok=True)
    _write_json(output / "dataset.json", dataset)
    return {**summary, "snapshot": snapshot, "files": len(files), "output": str(output / "dataset.json")}


def _json_bytes(value) -> bytes:
    return (json.dumps(value, ensure_ascii=False, indent=2) + "\n").encode("utf-8")
