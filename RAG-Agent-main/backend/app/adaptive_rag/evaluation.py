from __future__ import annotations

import math
import random
import string
from collections import Counter
from typing import Any, Sequence

from .routing import DIMENSION_NAMES


def normalize_answer(text: str) -> str:
    value = text.lower()
    value = "".join(char for char in value if char not in string.punctuation)
    value = " ".join(value.split())
    return value


def answer_scores(prediction: str, answers: Sequence[str]) -> tuple[float, float]:
    normalized = normalize_answer(prediction)
    candidates = [normalize_answer(item) for item in answers] or [""]
    exact = float(any(normalized == answer for answer in candidates))
    prediction_tokens = normalized.split()
    best_f1 = 0.0
    for answer in candidates:
        answer_tokens = answer.split()
        if not prediction_tokens or not answer_tokens:
            best_f1 = max(best_f1, float(prediction_tokens == answer_tokens))
            continue
        common = Counter(prediction_tokens) & Counter(answer_tokens)
        overlap = sum(common.values())
        if not overlap:
            continue
        precision = overlap / len(prediction_tokens)
        recall = overlap / len(answer_tokens)
        best_f1 = max(best_f1, 2 * precision * recall / (precision + recall))
    return exact, best_f1


def is_correct(record: dict[str, Any]) -> bool:
    if "correct" in record:
        return bool(record["correct"])
    answers = record.get("answers", [])
    return bool(answer_scores(str(record.get("prediction", "")), answers)[0]) and not record.get("error")


def evaluate_domain_records(records: Sequence[dict[str, Any]]) -> dict[str, Any]:
    if not records:
        return {"n": 0}
    answer_em = []
    answer_f1 = []
    route_correct = []
    dimension_correct: dict[str, list[float]] = {name: [] for name in DIMENSION_NAMES}
    evidence_recall = []
    latencies = []
    api_calls = 0
    for record in records:
        em, f1 = answer_scores(str(record.get("prediction", "")), record.get("answers", []))
        answer_em.append(em)
        answer_f1.append(f1)
        if record.get("gold_route"):
            route_correct.append(float(record.get("retrieval_type") == record["gold_route"]))
        gold_dimensions = record.get("gold_dimensions", {})
        predicted = record.get("predicted_dimensions", {})
        for name in DIMENSION_NAMES:
            if name in gold_dimensions:
                dimension_correct[name].append(float(predicted.get(name) == gold_dimensions[name]))
        gold_ids = set(record.get("gold_chunk_ids", []))
        if gold_ids:
            retrieved = set(record.get("retrieved_chunk_ids", [])[:10])
            evidence_recall.append(len(gold_ids & retrieved) / len(gold_ids))
        if record.get("latency_sec") is not None:
            latencies.append(float(record["latency_sec"]))
        api_calls += int(record.get("usage", {}).get("api_calls", 0))
    return {
        "n": len(records),
        "answer_em": 100 * _mean(answer_em),
        "answer_f1": 100 * _mean(answer_f1),
        "route_accuracy": 100 * _mean(route_correct) if route_correct else None,
        "dimension_accuracy": {
            name: 100 * _mean(values) if values else None for name, values in dimension_correct.items()
        },
        "evidence_recall_at_10": 100 * _mean(evidence_recall) if evidence_recall else None,
        "error_rate": 100 * _mean([float(bool(item.get("error"))) for item in records]),
        "mean_latency_sec": _mean(latencies) if latencies else None,
        "api_calls": api_calls,
        "retrieval_rate": 100 * _mean([float(item.get("retrieval_type") != "Simple") for item in records]),
    }


def paired_accuracy_comparison(
    a: Sequence[dict[str, Any]],
    b: Sequence[dict[str, Any]],
    *,
    n_boot: int = 2000,
    seed: int = 42,
) -> dict[str, Any]:
    if len(a) != len(b) or not a:
        raise ValueError("Paired evaluation requires the same non-empty samples")
    correct_a = [is_correct(item) for item in a]
    correct_b = [is_correct(item) for item in b]
    observed = _mean([float(x) for x in correct_a]) - _mean([float(x) for x in correct_b])
    rng = random.Random(seed)
    differences = []
    for _ in range(max(0, n_boot)):
        indices = [rng.randrange(len(a)) for _ in a]
        differences.append(
            _mean([float(correct_a[index]) for index in indices])
            - _mean([float(correct_b[index]) for index in indices])
        )
    differences.sort()
    a_only = sum(x and not y for x, y in zip(correct_a, correct_b, strict=True))
    b_only = sum(y and not x for x, y in zip(correct_a, correct_b, strict=True))
    discordant = a_only + b_only
    smaller = min(a_only, b_only)
    probability = (
        min(1.0, 2.0 * sum(math.comb(discordant, k) for k in range(smaller + 1)) / (2**discordant))
        if discordant
        else 1.0
    )
    return {
        "n": len(a),
        "accuracy_a": 100 * _mean([float(x) for x in correct_a]),
        "accuracy_b": 100 * _mean([float(x) for x in correct_b]),
        "difference_a_minus_b": 100 * observed,
        "ci95": _percentile_interval(differences),
        "mcnemar": {"a_only": a_only, "b_only": b_only, "p_value": probability},
        "n_boot": n_boot,
        "seed": seed,
    }


def _mean(values: Sequence[float]) -> float:
    return sum(values) / max(1, len(values))


def _percentile_interval(values: Sequence[float]) -> list[float | None]:
    if not values:
        return [None, None]
    low = values[int(0.025 * (len(values) - 1))]
    high = values[int(0.975 * (len(values) - 1))]
    return [100 * low, 100 * high]
