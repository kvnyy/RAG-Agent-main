from __future__ import annotations

from itertools import product
from typing import Mapping

DIMENSION_NAMES = ("commonsense", "temporal", "specificity", "precision", "ambiguity")
SIMPLE = "Simple"
BM25_RETRIEVAL = "BM25-Retrieval"
TREE_RETRIEVAL = "Tree-Retrieval"


def normalize_dimensions(dimensions: Mapping[str, str] | None) -> dict[str, str]:
    values = dimensions or {}
    return {
        name: values.get(name, "low") if values.get(name, "low") in {"low", "high"} else "low"
        for name in DIMENSION_NAMES
    }


def apply_rules(dimensions: Mapping[str, str] | None) -> str:
    """The original three-route rule, including its priority and fallback."""
    dims = normalize_dimensions(dimensions)
    if dims["commonsense"] == "high" and dims["ambiguity"] == "low":
        return SIMPLE
    high_count = sum(
        dims[name] == "high" for name in ("temporal", "specificity", "precision", "ambiguity")
    )
    if high_count >= 3:
        return TREE_RETRIEVAL
    return BM25_RETRIEVAL


def platform_route(label: str) -> str:
    return {SIMPLE: "direct", TREE_RETRIEVAL: "multi_hop"}.get(label, "single_hop")


def all_dimension_combinations():
    for values in product(("low", "high"), repeat=len(DIMENSION_NAMES)):
        yield dict(zip(DIMENSION_NAMES, values, strict=True))
