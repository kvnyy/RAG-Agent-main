"""Standalone runner and separate gold-based retrieval evaluation."""

import argparse
import csv
import json
from collections import Counter
from dataclasses import asdict
from hashlib import sha256
from pathlib import Path
from time import perf_counter

from . import iteration, routing, rq1_dataset, verification
from .corpus import load_corpus
from .evidence import Role
from .model import ModelError, Ollama
from .retrieval import Retriever

LEGACY_ROUTING = ("global", "routed")
ARMS = {"routing": routing.ARMS, "verification": ("concat", "verify"), "iteration": iteration.ARMS}


def write_json(path, value):
    path.write_text(json.dumps(value, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")


def questions_from(raw):
    questions = json.loads(raw)
    ids = set()
    if not isinstance(questions, list) or not questions:
        raise ValueError("Expected a nonempty question list")
    for row in questions:
        if (not isinstance(row, dict) or set(row) != {"qid", "question"}
                or not all(isinstance(x, str) and x.strip() for x in row.values()) or row["qid"] in ids):
            raise ValueError("Expected unique qid/question rows only; no gold fields")
        ids.add(row["qid"])
    return questions


def _counters(results):
    calls = [draft for r in results for draft in r["drafts"]]
    counts = Counter(d["status"] for d in calls)
    totals = {"attempted_calls": len(calls), "model_status": dict(counts),
        "arm_wall_seconds": sum(r["seconds"] for r in results),
        "shared_first_lookup_seconds": sum(r["shared_first_lookup_seconds"] for r in results),
        "retrieval_rounds": sum(r.get("retrieval_rounds", 0) for r in results)}
    for key in ("input_tokens", "output_tokens"):
        values = [d[key] for d in calls if d.get(key) is not None]
        totals[key] = {"total": sum(values) if values else None, "reported_calls": len(values)}
    return totals


def _routing_row(arm, ranking, route):
    triggered = route.mode != "direct"
    if not triggered:
        retained = ()
    else:
        global_baseline = arm in {"fixed_single_round", "rowen_trigger"}
        retained = tuple(hit.evidence for hit in routing.select(ranking, route, global_baseline=global_baseline))
    return {
        "route": asdict(route),
        "predicted_route": routing.predicted_route(arm, route),
        "predicted_roles": routing.predicted_roles(arm, route),
        "first_round_candidate_ids": [e.id for e in retained],
        "retrieval_triggered": triggered,
        "retrieval_rounds": int(triggered),
        "status": "ok",
    }, retained


def run(args, model_factory=Ollama):
    if not 1 <= args.k <= 5 or (args.stage == "iteration" and not args.k <= args.total <= 15):
        raise ValueError("Expect 1 <= k <=5 and k <= total <= 15 for iteration")
    raw_questions = args.questions.read_bytes()
    questions = questions_from(raw_questions)
    corpus = load_corpus(args.snapshot_root, args.manifest)
    retriever = Retriever(corpus.evidence)
    model = model_factory(args.model) if args.stage != "routing" else None
    if args.stage == "routing":
        arms = routing.ARMS if getattr(args, "arms", "rq1") == "rq1" else LEGACY_ROUTING
    else:
        arms = ARMS[args.stage]
    args.output.mkdir(parents=True, exist_ok=False)
    by_evidence_id = {e.id: e for e in retriever.evidence}
    meta = {"schema": 2 if args.stage == "routing" else 1, "stage": args.stage, "arms": arms,
        "snapshot": corpus.snapshot, "manifest_sha256": corpus.manifest_sha256,
        "questions_sha256": sha256(raw_questions).hexdigest(),
        "k": args.k, "total_limit": args.total if args.stage == "iteration" else None,
        "model": model.info if model else None, "retriever": "bm25_positive_idf_v1",
        "locator_kinds": dict(Counter(e.locator_kind for e in corpus.evidence))}
    if model:
        meta["prompts_sha256"] = sha256(json.dumps(
            [verification.COMMON, verification.GUIDES, verification.ANSWER_SCHEMA], ensure_ascii=False
        ).encode()).hexdigest()
    write_json(args.output / "config.json", meta)
    rows = []
    path = args.output / "rows.jsonl"
    with path.open("x", encoding="utf-8", newline="\n") as stream:
        for idx, q in enumerate(questions):
            question = q["question"]
            shared_route = routing.plan(question, args.k)
            lookup_start = perf_counter()
            ranking = retriever.rank(question) if args.stage == "routing" or shared_route.mode != "direct" else ()
            shared_first_lookup_seconds = perf_counter() - lookup_start
            first = tuple(hit.evidence for hit in routing.select(ranking, shared_route))
            for arm in (arms if idx % 2 ==0 else arms[::-1]):
                start = perf_counter()
                row = {**q, "arm": arm, "route": asdict(shared_route), "drafts": [], "trace": []}
                if args.stage == "routing":
                    route = shared_route if arm == "heuristic_routed" else routing.route_for(arm, question, args.k)
                    update, retained = _routing_row(arm, ranking, route)
                    row.update(update)
                elif shared_route.mode == "direct":
                    row.update(status="not_applicable_generic", candidate_ids=[], retrieval_triggered=False,
                                retrieval_rounds=0)
                    retained = ()
                elif args.stage == "verification":
                    draft = verification.assess(model, question, first, corpus.snapshot, arm,
                                shared_route.required_roles)
                    retained = first
                    row.update(status=draft["status"], drafts=[draft], candidate_ids=[e.id for e in first],
                                retrieval_rounds=1)
                else:
                    result = iteration.run(question, first, shared_route, corpus.snapshot, corpus.roles,
                            retriever, model, arm, total_limit=args.total)
                    retained = tuple(by_evidence_id[eid] for eid in result["candidate_ids"])
                    row.update(result, status=result["drafts"][-1]["status"],
                                retrieval_rounds=1 + sum("followup" in r for r in result["trace"]))
                row.update(seconds=perf_counter() - start,
                            shared_first_lookup_seconds=shared_first_lookup_seconds,
                            candidates=[e.record() for e in retained])
                stream.write(json.dumps(row, ensure_ascii=False) + "\n")
                stream.flush()
                rows.append(row)
            print(f"{args.stage}: {idx + 1}/{len(questions)}", flush=True)
    if model:
        model.assert_unchanged()
    write_json(args.output / "seal.json", {"rows_sha256": sha256(path.read_bytes()).hexdigest(),
        "config_sha256": sha256((args.output / "config.json").read_bytes()).hexdigest(),
        "slots": len(rows)})
    write_json(args.output / "summary.json", {arm: {
        "rows": sum(r["arm"] == arm for r in rows),
        "statuses": dict(Counter(r["status"] for r in rows if r["arm"] == arm)),
        "stop_reasons": dict(Counter(r["stop_reason"] for r in rows
                if r["arm"] == arm and "stop_reason" in r)),
        **_counters([r for r in rows if r["arm"] == arm]),
        } for arm in arms})


def _load_sealed(root):
    config = (root / "config.json").read_bytes()
    rows = (root / "rows.jsonl").read_bytes()
    seal = json.loads((root / "seal.json").read_bytes())
    if (seal["config_sha256"] != sha256(config).hexdigest()
            or seal["rows_sha256"] != sha256(rows).hexdigest()):
        raise ValueError("Run seal mismatch")
    parsed = [json.loads(line) for line in rows.splitlines()]
    if len(parsed) != seal["slots"]:
        raise ValueError("Run slot count mismatch")
    return json.loads(config), parsed


def _group_hit(group, evidence):
    for loc in group:
        spans = sorted((c["start"], c["end"]) for c in evidence
                if c["source_id"] == loc["source_id"] and c["unit"] == loc["unit"])
        cursor = loc["start"]
        for start, end in spans:
            if start <= cursor <= end:
                cursor = end + 1
            if cursor > loc["end"]:
                return True
    return False


def _macro_f1(pairs):
    labels = list(routing.THREE_WAY)
    per_class = {}
    confusion = {g: {p:0 for p in labels} for g in labels}
    for g, p in pairs:
        if g not in labels or p not in labels:
            raise ValueError("Invalid route label in three-way scoring")
        confusion[g][p] += 1
    f1s = []
    for label in labels:
        tp = sum(g == label and p == label for g, p in pairs)
        fp = sum(g != label and p == label for g, p in pairs)
        fn = sum(g == label and p != label for g, p in pairs)
        support = sum(g == label for g, _ in pairs)
        precision = tp / (tp + fp) if tp + fp else 0.0
        recall = tp / (tp + fn) if tp + fn else 0.0
        f1 = 2 * precision * recall / (precision + recall) if precision + recall else 0.0
        per_class[label] = {"precision": precision, "recall": recall, "f1": f1, "support": support}
        f1s.append(f1)
    return sum(f1s) / len(f1s), per_class, confusion


def _binary_f1(pairs):
    tp = sum(a and b for a, b in pairs)
    fp = sum(not a and b for a, b in pairs)
    fn = sum(a and not b for a, b in pairs)
    tn = sum(not a and not b for a, b in pairs)
    precision = tp / (tp + fp) if tp + fp else None
    recall = tp / (tp + fn) if tp + fn else None
    f1 = 2 * precision * recall / (precision + recall) if precision and recall else None
    return {"tp": tp, "fp": fp, "fn": fn, "tn": tn,
        "precision": precision, "recall": recall, "f1": f1}


def score(args):
    meta, rows = _load_sealed(args.run)
    raw_gold = args.gold.read_bytes()
    gold = json.loads(raw_gold)
    if gold["snapshot"] != meta["snapshot"] or gold["questions_sha256"] != meta["questions_sha256"]:
        raise ValueError("Gold must correspond to the frozen snapshot and questions")
    by_id = {g["qid"]: g for g in gold["questions"]}
    expected = {(qid, arm) for qid in by_id for arm in meta["arms"]}
    if len(by_id) != len(gold["questions"]) or len(rows) != len(expected) or {
            (r["qid"], r["arm"]) for r in rows
        } != expected:
        raise ValueError("Gold and run must contain exactly the same question/arm slots")
    results = []
    for row in rows:
        gold_row = by_id[row["qid"]]
        roles = {Role(r) for r in gold_row["roles"]}
        groups = gold_row["groups"]
        for group in groups:
            if not group or any(loc["unit"] not in {"line", "paragraph"}
                or type(loc["start"]) is not int or type(loc["end"]) is not int
                or not 1 <= loc["start"] <= loc["end"] for loc in group):
                raise ValueError("Invalid gold evidence coordinates")
        candidates = row["candidates"]
        found = sum(_group_hit(g, candidates) for g in groups)
        planned = set(row.get("predicted_roles") or [])
        if row.get("predicted_roles") is None and row["arm"] == "routed":
            planned = set(row["route"]["required_roles"])
        needs_retrieval = gold_row.get("needs_retrieval", True if roles or groups else None)
        if needs_retrieval is not None and type(needs_retrieval) is not bool:
            raise ValueError("Expected boolean needs_retrieval when provided")
        route_gold = gold_row.get("route_gold")
        if route_gold is not None and route_gold not in routing.THREE_WAY:
            raise ValueError("Invalid route_gold in gold file")
        planned_known = row.get("predicted_roles") is not None or row["arm"] == "routed"
        results.append({
            "qid": row["qid"], "arm": row["arm"], "status": row["status"],
            "route_gold": route_gold, "predicted_route": row.get("predicted_route"),
            "needs_retrieval": needs_retrieval,
            "retrieval_triggered": bool(row["retrieval_rounds"]),
            "roles_found": len(roles & {c["role"] for c in candidates}), "roles_total": len(roles),
            "planned_roles_found": len(roles & planned) if planned_known else None,
            "groups_found": found, "groups_total": len(groups),
            "all_groups_found": found == len(groups) if groups else None,
            "stop_reason": row.get("stop_reason"), "seconds": row["seconds"],
        })
    args.output.mkdir(parents=True, exist_ok=False)
    with (args.output / "coverage.csv").open("x", encoding="utf-8-sig", newline="") as stream:
        writer = csv.DictWriter(stream, fieldnames=list(results[0]))
        writer.writeheader()
        writer.writerows(results)
    summary = {}
    for arm in meta["arms"]:
        subset = [r for r in results if r["arm"] == arm]
        annotated = [r for r in subset if r["groups_total"]]
        role_total = sum(r["roles_total"] for r in subset)
        labeled = [r for r in subset if r["needs_retrieval"] is not None]
        must_search = [r for r in labeled if r["needs_retrieval"]]
        missed_search = sum(not r["retrieval_triggered"] for r in must_search)
        scored = [r for r in subset
                if r["route_gold"] is not None and r["predicted_route"] is not None]
        route_pairs = [(r["route_gold"], r["predicted_route"]) for r in scored]
        trigger_pairs = [(bool(r["needs_retrieval"]), bool(r["retrieval_triggered"]))
                for r in labeled]
        binary = _binary_f1(trigger_pairs) if trigger_pairs else None
        macro_f1, per_class, confusion = _macro_f1(route_pairs) if route_pairs else (None, None, None)
        retrieval_annotated = [r for r in annotated if r["route_gold"] != "direct"]
        single = [r for r in retrieval_annotated if r["route_gold"] == "single_hop"]
        multi = [r for r in retrieval_annotated if r["route_gold"] == "multi_hop"]
        unnecessary = sum(r["retrieval_triggered"] and not r["needs_retrieval"] for r in labeled)
        summary[arm] = {
            "questions": len(subset), "evidence_annotated": len(annotated),
            "retrieval_trigger_annotated": len(labeled),
            "must_retrieve_questions": len(must_search),
            "missed_retrieval_questions": missed_search,
            "missed_retrieval_rate": missed_search / len(must_search) if must_search else None,
            "unnecessary_retrieval_questions": unnecessary,
            "unnecessary_retrieval_rate": unnecessary / len(labeled) if labeled else None,
            "routing_macro_f1": macro_f1,
            "routing_per_class": per_class,
            "routing_confusion_matrix": confusion,
            "retrieval_trigger_binary_f1": binary,
            "retrieval_trigger_f1": binary["f1"] if binary else None,
            "planned_role_recall": (sum(r["planned_roles_found"] or 0 for r in subset) / role_total
                if role_total and arm in routing.SOURCE_ARMS else None),
            "required_source_recall": (sum(r["planned_roles_found"] or 0 for r in subset) / role_total
                if role_total and arm in routing.SOURCE_ARMS else None),
            "macro_evidence_recall": (sum(r["groups_found"] / r["groups_total"]
                for r in retrieval_annotated) / len(retrieval_annotated)
                if retrieval_annotated else None),
            "first_round_evidence_recall_at_k": (sum(r["groups_found"] / r["groups_total"]
                for r in retrieval_annotated) / len(retrieval_annotated)
                if retrieval_annotated else None),
            "first_round_single_hop_recall_at_k": (sum(r["groups_found"] / r["groups_total"]
                for r in single) / len(single) if single else None),
            "first_round_multi_hop_recall_at_k": (sum(r["groups_found"] / r["groups_total"]
                for r in multi) / len(multi) if multi else None),
            "full_evidence_questions": sum(r["all_groups_found"] for r in annotated),
            "role_slots": role_total,
            "retrieved_role_recall": (sum(r["roles_found"] for r in subset) / role_total
                if role_total else None),
        }
    write_json(args.output / "coverage.json",
        {"kind": "coordinate_coverage_not_semantic_accuracy",
            "gold_sha256": sha256(raw_gold).hexdigest(), "arms": summary})


def blind(args):
    import random

    meta, rows = _load_sealed(args.run)
    if meta["stage"] == "routing":
        raise ValueError("Routing does not generate answers for blind review")
    random.Random(42).shuffle(rows)
    args.output.mkdir(parents=True, exist_ok=False)
    mapping = {}
    with (args.output / "review.jsonl").open("x", encoding="utf-8", newline="\n") as stream:
        for n, row in enumerate(rows,1):
            label = f"S{n:05}"
            mapping[label] = {"qid": row["qid"], "arm": row["arm"]}
            draft = row["drafts"][-1] if row["drafts"] else {}
            record = {"review_id": label, "question": row["question"], "status": row["status"],
                    "answer": draft.get("value") if row["status"] == "ok" else None,
                    "candidates": row["candidates"], "review": None}
            stream.write(json.dumps(record, ensure_ascii=False) + "\n")
    write_json(args.output / "unblind.json", mapping)


def build_rq1(args):
    summary = rq1_dataset.build(args.source_root, args.authoring, args.output)
    print(json.dumps(summary, ensure_ascii=False, indent=2))


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    subs = cli.add_subparsers(dest="stage", required=True)
    for stage in ARMS:
        p = subs.add_parser(stage)
        for name in ("snapshot-root", "manifest", "questions", "output"):
            p.add_argument(f"--{name}", type=Path, required=True)
        p.add_argument("--k", type=int, default=5)
        if stage == "routing":
            p.add_argument("--arms", choices=("rq1", "legacy"), default="rq1")
        else:
            p.add_argument("--model", required=True,
                help="Installed local Ollama model, including its tag")
        if stage == "iteration":
            p.add_argument("--total", type=int, default=15)
    p = subs.add_parser("build-rq1")
    for name in ("source-root", "authoring", "output"):
        p.add_argument(f"--{name}", type=Path, required=True)
    for stage, options in (("score", ("run", "gold", "output")), ("blind", ("run", "output"))):
        p = subs.add_parser(stage)
        for name in options:
            p.add_argument(f"--{name}", type=Path, required=True)
    args = cli.parse_args()
    try:
        if args.stage != "build-rq1":
            root = Path(__file__).resolve().parents[1]
            output = args.output.resolve()
            if output.is_relative_to(root) and (
                            output == root / "data" or not output.is_relative_to(root / "data")):
                raise ValueError(
                    "Use a new output directory under ignored data/ or an external local directory")
        {"score": score, "blind": blind, "build-rq1": build_rq1}.get(args.stage, run)(args)
    except (OSError, ValueError, KeyError, TypeError, AttributeError, ModelError) as exc:
        cli.exit(1, f"Experiment stopped ({type(exc).__name__})\n"
                if not isinstance(exc, ModelError) else f"Experiment stopped: {exc}\n")


if __name__ == "__main__":
    main()
