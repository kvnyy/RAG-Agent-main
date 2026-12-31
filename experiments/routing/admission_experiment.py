"""Layer-1 direct-answer admission experiment runner and scorer."""

from __future__ import annotations

import json
from collections import Counter
from hashlib import sha256
from pathlib import Path
from time import perf_counter

from ..common.model import Ollama
from .layers import direct


def _load_jsonl(path: Path, *, contents: bytes | None = None) -> list[dict]:
    records = []
    contents = path.read_bytes() if contents is None else contents
    for line_number, line in enumerate(contents.decode("utf-8").splitlines(), 1):
        if not line.strip():
            continue
        try:
            row = json.loads(line)
        except json.JSONDecodeError as exc:
            raise ValueError(f"Invalid JSON on line {line_number}") from exc
        if not isinstance(row, dict) or not {"qid", "question", "direct_gold"} <= row.keys():
            raise ValueError(f"Line {line_number} requires qid/question/direct_gold")
        if not isinstance(row["qid"], str) or not row["qid"]:
            raise ValueError(f"Line {line_number} has invalid qid")
        if not isinstance(row["question"], str) or not row["question"].strip():
            raise ValueError(f"Line {line_number} has invalid question")
        if type(row["direct_gold"]) is not bool:
            raise ValueError(f"Line {line_number} direct_gold must be boolean")
        records.append({"qid": row["qid"], "question": row["question"], "direct_gold": row["direct_gold"]})
    if not records:
        raise ValueError("Admission dataset must contain at least one question")
    if len({row["qid"] for row in records}) != len(records):
        raise ValueError("Admission dataset contains duplicate qid")
    return records


def run(args, model_factory=Ollama):
    data_path = args.dataset.resolve(strict=True)
    contents = data_path.read_bytes()
    records = _load_jsonl(data_path, contents=contents)
    arms = direct.ARM_NAMES if args.arms == "all" else (args.arms,)
    if any(arm not in direct.ARM_NAMES for arm in arms):
        raise ValueError(f"Invalid direct-admission arms: {arms}")
    model = None
    model_init_error = None
    if direct.MODEL_ARMS.intersection(arms):
        if not args.model:
            raise ValueError("A local model name is required for model-based admission arms")
        try:
            model = model_factory(args.model)
        except Exception as exc:  # noqa: BLE001 - initialization failure also fails closed.
            model_init_error = type(exc).__name__
    output = args.output
    output.mkdir(parents=True, exist_ok=False)
    with (output / "rows.jsonl").open("x", encoding="utf-8", newline="\n") as stream:
        for row in records:
            decisions = direct.admit_arms(row["question"], arms, model, model_init_error=model_init_error)
            start = perf_counter()
            for arm, (decision, diagnostics) in zip(arms, decisions, strict=True):
                result = {
                    "qid": row["qid"], "arm": arm,
                    "direct_admitted": decision.direct,
                    "retrieval_triggered": decision.retrieval_required,
                    "status": decision.status, "signal": decision.signal,
                    "attempted_calls": decision.attempted_calls,
                    "model_grade": decision.model_grade, "model_score": decision.model_score,
                    "veto_rule": decision.veto_rule, "model_result_source": decision.model_result_source,
                    "seconds": perf_counter() - start,
                }
                if diagnostics is not None:
                    result["diagnostics"] = diagnostics
                stream.write(json.dumps(result, ensure_ascii=False) + "\n")
                stream.flush()
                start = perf_counter()
    if model is not None and hasattr(model, "assert_unchanged"):
        model.assert_unchanged()
    config = {
        "experiment": direct.EXPERIMENT_VERSION,
        "dataset": str(data_path),
        "dataset_sha256": sha256(contents).hexdigest(),
        "arms": list(arms),
        "model_name": args.model if direct.MODEL_ARMS.intersection(arms) else None,
        "model": getattr(model, "info", None),
        "prompt": direct.GATE_PROMPT,
        "schema": direct.GATE_SCHEMA,
        "grade_scores": direct.GRADE_SCORES,
        "veto_rule_version": direct.VETO_RULE_VERSION,
    }
    (output / "config.json").write_text(json.dumps(config, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    (output / "arms.json").write_text(json.dumps({"arms": list(arms)}, indent=2) + "\n", encoding="utf-8")


def _metrics(pairs: list[tuple[bool, bool]]) -> dict:
    tp = sum(gold and pred for gold, pred in pairs)
    fp = sum(not gold and pred for gold, pred in pairs)
    fn = sum(gold and not pred for gold, pred in pairs)
    tn = sum(not gold and not pred for gold, pred in pairs)
    direct_total = tp + fp
    gold_direct = tp + fn
    retrieval_total = fp + tn
    return {
        "questions": len(pairs), "tp": tp, "fp": fp, "fn": fn, "tn": tn,
        "direct_precision": tp / direct_total if direct_total else None,
        "direct_recall": tp / gold_direct if gold_direct else None,
        "direct_f1": 2 * tp / (2 * tp + fp + fn) if 2 * tp + fp + fn else None,
        "direct_admission_rate": direct_total / len(pairs) if pairs else None,
        "unsafe_direct_rate": fp / direct_total if direct_total else None,
        "missed_retrieval_rate": fp / retrieval_total if retrieval_total else None,
        "generic_pass_rate": tp / gold_direct if gold_direct else None,
    }


def _v2_metrics(rows: list[dict], scores: dict) -> dict:
    grade_counts = dict.fromkeys(scores, 0)
    vetoes = Counter()
    calls = 0
    for row in rows:
        pred = row.get("direct_admitted")
        if type(pred) is not bool:
            raise ValueError("direct_admitted must be boolean")
        if row.get("retrieval_triggered") is not (not pred):
            raise ValueError("retrieval_triggered must complement direct_admitted")
        grade, model_score = row["model_grade"], row["model_score"]
        if grade is not None:
            if not isinstance(grade, str) or grade not in scores or model_score != scores[grade]:
                raise ValueError("Invalid model grade or score")
            grade_counts[grade] += 1
        elif model_score is not None:
            raise ValueError("No model score is allowed without a grade")
        veto = row["veto_rule"]
        if veto is not None:
            if not isinstance(veto, str) or not veto or grade is not None or row["status"] != "ok":
                raise ValueError("Invalid veto record")
            vetoes[veto] += 1
        expected_direct = row["arm"] in direct.MODEL_ARMS and row["status"] == "ok" and grade == "INDEPENDENT"
        if pred is not expected_direct:
            raise ValueError("direct_admitted disagrees with recorded decision inputs")
        attempted = row["attempted_calls"]
        if type(attempted) is not int or attempted not in (0, 1):
            raise ValueError("attempted_calls must be 0 or 1")
        calls += attempted
    return {"grade_counts": grade_counts, "veto_counts": dict(vetoes), "attempted_calls": calls}


def _paired_veto(gold: dict, by_slot: dict) -> dict:
    blocked_false, blocked_correct = [], []
    for qid, gold_direct in gold.items():
        llm = by_slot[qid, "llm_project_independence"]
        hybrid = by_slot[qid, "conservative_hybrid"]
        if hybrid["veto_rule"] is None:
            if any(hybrid[field] != llm[field] for field in ("direct_admitted", "status", "model_grade", "model_score")):
                raise ValueError("Paired arms must share classification when there is no veto")
        elif llm["direct_admitted"]:
            (blocked_correct if gold_direct else blocked_false).append(qid)
    return {
        "blocked_false_admissions": {"count": len(blocked_false), "qids": blocked_false},
        "blocked_correct_admissions": {"count": len(blocked_correct), "qids": blocked_correct},
    }


def score(args):
    dataset_path = args.dataset.resolve(strict=True)
    contents = dataset_path.read_bytes()
    config = json.loads((args.run / "config.json").read_text(encoding="utf-8"))
    if config.get("dataset_sha256") != sha256(contents).hexdigest():
        raise ValueError("Run and score dataset contents do not match")
    gold = {row["qid"]: row["direct_gold"] for row in _load_jsonl(dataset_path, contents=contents)}
    experiment = config.get("experiment")
    if experiment not in ("direct-admission-v1", direct.EXPERIMENT_VERSION):
        raise ValueError(f"Unsupported direct-admission experiment: {experiment}")
    v2 = experiment == direct.EXPERIMENT_VERSION
    arms = json.loads((args.run / "arms.json").read_text(encoding="utf-8"))["arms"]
    if not isinstance(arms, list) or not arms or not all(isinstance(arm, str) for arm in arms):
        raise ValueError("Invalid experiment arms")
    if len(arms) != len(set(arms)) or arms != config.get("arms"):
        raise ValueError("Run arm lists do not match or contain duplicate arms")
    if v2 and any(arm not in direct.ARM_NAMES for arm in arms):
        raise ValueError("Unknown v2 experiment arm")

    rows = [json.loads(line) for line in (args.run / "rows.jsonl").read_text(encoding="utf-8").splitlines()]
    expected = {(qid, arm) for qid in gold for arm in arms}
    by_slot = {(row.get("qid"), row.get("arm")): row for row in rows}
    if len(rows) != len(expected) or by_slot.keys() != expected:
        raise ValueError("Dataset and run must contain exactly the same question/arm slots")

    summary = {}
    for arm in arms:
        subset = [by_slot[qid, arm] for qid in gold]
        details = _v2_metrics(subset, config["grade_scores"]) if v2 else {}
        pairs = [(gold[row["qid"]], bool(row.get("direct_admitted", False))) for row in subset]
        metrics = _metrics(pairs)
        failures = sum(row.get("status") != "ok" for row in subset)
        metrics["gate_failures"] = failures
        metrics["gate_failure_rate"] = failures / len(subset)
        metrics["mean_seconds"] = sum(row.get("seconds", 0.0) for row in subset) / len(subset)
        summary[arm] = {**metrics, **details}
    report = {"arms": summary}
    if v2:
        report["experiment"] = experiment
        if direct.MODEL_ARMS.issubset(arms):
            report["paired_veto"] = _paired_veto(gold, by_slot)
    args.output.mkdir(parents=True, exist_ok=False)
    (args.output / "coverage.json").write_text(json.dumps(report, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
