from __future__ import annotations

import hashlib
import json
import random
import re
from typing import Any, Sequence

from .contracts import AdaptiveRagLanguageModelPort
from .prompting import conversation_history_text
from .routing import DIMENSION_NAMES, normalize_dimensions

DIMENSION_SYSTEM_PROMPT = """You are an expert semantic analyst. Analyze the MEANING and CHARACTERISTICS of each question and assign low or high to five dimensions:
- commonsense: Does the question rely on widely known, general knowledge?
- temporal: Does the question require up-to-date or time-sensitive information?
- specificity: Is the question about a very specific, niche, or proprietary topic?
- precision: Does the question demand a highly accurate or exact answer?
- ambiguity: Is the question vague, unclear, or open to multiple interpretations?
Output ONLY one valid JSON object with exactly these five keys. Do not add explanations."""


def normalize_question(question: str) -> str:
    value = re.sub(r"\s+", " ", question.strip()).lower()
    return value if value.endswith((".", "!", "?")) else value + "."


def parse_dimensions(text: str) -> dict[str, str] | None:
    start, end = text.find("{"), text.rfind("}")
    if start < 0 or end < start:
        return None
    try:
        value = json.loads(text[start : end + 1])
    except (json.JSONDecodeError, TypeError):
        return None
    if not isinstance(value, dict) or set(value) != set(DIMENSION_NAMES):
        return None
    if any(value.get(name) not in {"low", "high"} for name in DIMENSION_NAMES):
        return None
    return normalize_dimensions(value)


class DimensionPredictor:
    def __init__(self, model: AdaptiveRagLanguageModelPort, config: dict[str, Any]):
        self.model = model
        self.examples = [
            item for item in config.get("examples", [])
            if item.get("question") and isinstance(item.get("dimensions"), dict)
        ]
        self.num_shots = max(0, int(config.get("num_shots", 3)))
        self.max_retries = max(1, int(config.get("max_retries", 2)))
        self.seed = int(config.get("seed", 42))
        self.system_prompt = str(config.get("system_prompt", DIMENSION_SYSTEM_PROMPT))

    def predict(
        self,
        question: str,
        *,
        history: Sequence[dict[str, str]] = (),
    ) -> tuple[dict[str, str], dict[str, Any]]:
        digest = hashlib.sha256(question.encode("utf-8")).digest()
        rng = random.Random(self.seed + int.from_bytes(digest[:8], "big"))
        count = min(self.num_shots, len(self.examples))
        selected = rng.sample(self.examples, count) if count else []
        example_text = "\n\n".join(
            "Question: "
            + str(item["question"]).strip()
            + "\nDimensions: "
            + json.dumps(normalize_dimensions(item["dimensions"]), ensure_ascii=False)
            for item in selected
        )
        history_text = conversation_history_text(history)
        prompt = (
            ("Study these labelled examples:\n" + example_text + "\n\n" if example_text else "")
            + (
                "Previous conversation for resolving the current question:\n"
                + history_text
                + "\n\n"
                if history_text
                else ""
            )
            + "Now analyze the current question in that context:\nQuestion: "
            + question.strip()
            + "\nDimensions:"
        )
        errors: list[str] = []
        for _attempt in range(self.max_retries):
            output = self.model.generate(
                [prompt], system_prompt=self.system_prompt, max_new_tokens=256, temperature=0.0
            )
            parsed = parse_dimensions(output.text[0])
            if parsed is not None:
                return parsed, {
                    "success": True,
                    "attempts": len(errors) + 1,
                    "example_questions": [item["question"] for item in selected],
                }
            errors.append("invalid_dimension_json")
        return normalize_dimensions(None), {
            "success": False,
            "attempts": self.max_retries,
            "example_questions": [item["question"] for item in selected],
            "errors": errors,
        }
