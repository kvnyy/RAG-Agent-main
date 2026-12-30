"""Build and validate a frozen RQ1 routing dataset from curated authoring records."""

from __future__ import annotations

import json
import shutil
from collections import Counter
from hashlib import sha256
from pathlib import Path

from .corpus import load_corpus
from .evidence import Role

ROUTES = {"direct", "single_hop", "multi_hop"}
SUPPORTED_FORMATS = {"c", "markdown", "text", "docx"}
EXCLUDED_PARTS = {
    "04_candidate_ai",
    "objects",
    "listings",
    "build",
    "generated",
    "generated_code",
}
EXCLUDED_SUFFIXES = {
    ".o", ".obj", ".lst", ".map", ".crf", ".d", ".dep", ".axf", ".hex", ".hexa", ".bin",
    ".lib", ".lnp", ".sbr", ".sct", ".iex", ".dbgconf", ".uvopt", ".uvoptx", ".tmp", ".zip", ".rar",
    ".pcbdoc", ".schdoc", ".prjpcb", ".prjpcbstructure", ".dwg", ".dxf", ".step",
}


def _write_json(path: Path, value) -> None:
    path.write_text(json.dumps(value, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")


def _canonical_relative(value: str) -> Path:
    if not isinstance(value, str) or not value.strip() or "\\" in value or ":" in value:
        raise ValueError("Expected canonical forward-slash relative source path")
    path = Path(value)
    if path.is_absolute() or any(part in {"", ".", ".."} for part in path.parts):
        raise ValueError("Expected canonical relative source path")
    return path


def _is_excluded(path: Path) -> bool:
    lowered = {part.casefold() for part in path.parts}
    return bool(lowered & EXCLUDED_PARTS) or path.suffix.casefold() in EXCLUDED_SUFFIXES or path.name.startswith("~$")


def _validate_source(source: dict, ids: set[str], paths: set[str]) -> None:
    required = {"id", "path", "role", "format", "revision"}
    if not isinstance(source, dict) or not required <= source.keys():
        raise ValueError("Each authoring source requires id/path/role/format/revision")
    if not all(isinstance(source[key], str) and source[key].strip() for key in required):
        raise ValueError("Source fields must be nonempty strings")
    path = _canonical_relative(source["path"])
    if _is_excluded(path):
        raise ValueError(f"Excluded source cannot enter RQ1 snapshot: {source['path']}")
    if source["format"] not in SUPPORTED_FORMATS:
        raise ValueError(f"Unsupported RQ1 source format: {source['format']}")
    role = Role(source["role"])
    if (source["format"] == "c") != (role == Role.CODE):
        raise ValueError("Only code role may use c format, and code role must use c format")
    path_key = source["path"].casefold()
    if source["id"] in ids or path_key in paths:
        raise ValueError("Duplicate authoring source id or path")
    ids.add(source["id"])
    paths.add(path_key)


def _validate_question(row: dict, qids: set[str]) -> None:
    required = {
        "qid", "project_id", "question_type", "question", "route_gold", "roles", "groups",
        "hop_rationale", "verification_status",
    }
    if not isinstance(row, dict) or not required <= row.keys():
        raise ValueError("Incomplete RQ1 authoring question")
    for key in ("qid", "project_id", "question_type", "question", "route_gold", "verification_status"):
        if not isinstance(row[key], str) or not row[key].strip():
            raise ValueError(f"Expected nonempty string field: {key}")
    if row["qid"] in qids:
        raise ValueError("Duplicate RQ1 qid")
    qids.add(row["qid"])
    if row["route_gold"] not in ROUTES:
        raise ValueError("route_gold must be direct, single_hop, or multi_hop")
    if not isinstance(row["roles"], list) or not all(isinstance(role, str) for role in row["roles"]):
        raise ValueError("roles must be a list of role strings")
    roles = [Role(role) for role in row["roles"]]
    if len(set(roles)) != len(roles):
        raise ValueError("Duplicate required roles are not allowed")
    if not isinstance(row["groups"], list):
        raise TypeError("groups must be a list")
    if row["route_gold"] == "direct" and (roles or row["groups"]):
        raise ValueError("direct questions cannot require corpus roles or evidence groups")
    if row["route_gold"] != "direct" and not roles and not row["groups"]:
        raise ValueError("retrieval questions require at least one role or evidence group")
    if row["route_gold"] == "multi_hop" and (
        not isinstance(row["hop_rationale"], str) or not row["hop_rationale"].strip()
    ):
        raise ValueError("multi_hop questions require a hop_rationale")
    if row["verification_status"] != "human_verified":
        raise ValueError("Only human_verified authoring rows may enter frozen gold")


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
                raise ValueError(f"Gold coordinate is not covered by frozen corpus: {loc}")


def build(source_root: Path, authoring_path: Path, output: Path) -> dict:
    """Create snapshot/, manifest.json, questions.json, gold.json and dataset_summary.json."""
    source_root = source_root.resolve(strict=True)
    authoring = json.loads(authoring_path.read_text(encoding="utf-8"))
    if not isinstance(authoring, dict) or not isinstance(authoring.get("snapshot"), str) or not authoring["snapshot"].strip():
        raise ValueError("Authoring file requires a nonempty snapshot")
    if not isinstance(authoring.get("sources"), list) or not authoring["sources"]:
        raise ValueError("Authoring file requires a nonempty sources list")
    if not isinstance(authoring.get("questions"), list) or not authoring["questions"]:
        raise ValueError("Authoring file requires a nonempty questions list")

    output.mkdir(parents=True, exist_ok=False)
    snapshot_root = output / "snapshot"
    snapshot_root.mkdir()

    source_ids: set[str] = set()
    source_paths: set[str] = set()
    manifest_files = []
    for source in authoring["sources"]:
        _validate_source(source, source_ids, source_paths)
        relative = _canonical_relative(source["path"])
        origin = (source_root / relative).resolve(strict=True)
        if not origin.is_relative_to(source_root) or not origin.is_file():
            raise ValueError("Authoring source must resolve inside source root")
        target = snapshot_root / relative
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(origin, target)
        raw = target.read_bytes()
        entry = {
            "id": source["id"],
            "path": relative.as_posix(),
            "role": source["role"],
            "format": source["format"],
            "revision": source["revision"],
            "sha256": sha256(raw).hexdigest(),
        }
        for key in ("release", "encoding", "conditions"):
            if key in source:
                entry[key] = source[key]
        manifest_files.append(entry)

    manifest = {"snapshot": authoring["snapshot"], "files": manifest_files}
    manifest_path = output / "manifest.json"
    _write_json(manifest_path, manifest)
    corpus = load_corpus(snapshot_root, manifest_path)

    qids: set[str] = set()
    questions = []
    gold_questions = []
    route_counts = Counter()
    project_counts = Counter()
    type_counts = Counter()
    role_counts = Counter()
    for row in authoring["questions"]:
        _validate_question(row, qids)
        _validate_groups(row["groups"], corpus.evidence)
        questions.append({"qid": row["qid"], "question": row["question"]})
        route = row["route_gold"]
        route_counts[route] += 1
        project_counts[row["project_id"]] += 1
        type_counts[row["question_type"]] += 1
        role_counts.update(row["roles"])
        gold_questions.append({
            "qid": row["qid"],
            "route_gold": route,
            "needs_retrieval": route != "direct",
            "roles": row["roles"],
            "groups": row["groups"],
            "project_id": row["project_id"],
            "question_type": row["question_type"],
            "hop_rationale": row["hop_rationale"],
        })

    questions_path = output / "questions.json"
    _write_json(questions_path, questions)
    gold = {
        "snapshot": corpus.snapshot,
        "questions_sha256": sha256(questions_path.read_bytes()).hexdigest(),
        "questions": gold_questions,
    }
    _write_json(output / "gold.json", gold)
    summary = {
        "snapshot": corpus.snapshot,
        "manifest_sha256": corpus.manifest_sha256,
        "questions": len(questions),
        "sources": len(manifest_files),
        "routes": dict(sorted(route_counts.items())),
        "projects": dict(sorted(project_counts.items())),
        "question_types": dict(sorted(type_counts.items())),
        "required_roles": dict(sorted(role_counts.items())),
    }
    _write_json(output / "dataset_summary.json", summary)
    return summary
