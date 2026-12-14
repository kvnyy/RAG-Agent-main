from __future__ import annotations

from collections.abc import Sequence

from backend.app.adaptive_rag.contracts import GenerationOutput
from backend.app.adaptive_rag.prompting import TREE_SYSTEM_PROMPT, USEFUL_SYSTEM_PROMPT
from backend.app.adaptive_rag.tree import TreeRetrievalGenerator
from backend.app.domain.models import Evidence


class OnlyFirstReranker:
    is_cross_encoder = True

    def score(self, _query, texts):
        return [1.0 if "used" in text else 0.0 for text in texts]


class TerminalModel:
    def __init__(self):
        self.action_calls = 0

    def generate(self, inputs: Sequence[str], **kwargs):
        system = kwargs.get("system_prompt", "")
        if system == USEFUL_SYSTEM_PROMPT:
            return GenerationOutput(["Yes"] * len(inputs), [None] * len(inputs))
        assert system == TREE_SYSTEM_PROMPT
        if "Generate only the next sub-question" in inputs[0]:
            self.action_calls += 1
            return GenerationOutput(
                ["Now we can answer the question: original"] * len(inputs), [None] * len(inputs)
            )
        return GenerationOutput(["The answer is grounded."] * len(inputs), [None] * len(inputs))


class AlwaysEntailment:
    def classify(self, _premise, _hypothesis):
        return "Entailment"


def test_tree_used_evidence_comes_from_terminal_path_prompts_not_all_candidates():
    used = Evidence("used", "d1", "v1", "used.txt", "used evidence", 1.0)
    unused = Evidence("unused", "d2", "v2", "unused.txt", "unused evidence", 0.9)
    generator = TreeRetrievalGenerator(
        TerminalModel(), OnlyFirstReranker(), AlwaysEntailment(),
        {"n_confidence": 2, "early_stop_base": 2, "n_actions": 1, "n_iters": 1, "depth_limit": 1, "context_top_k": 1},
    )

    answer, trace = generator.generate("original", [used, unused])

    assert answer == "grounded"
    assert trace["used_evidence_ids"] == ("used",)
    assert trace["context_evidence_ids"] == ("used",)
    assert "unused" not in trace["used_evidence_ids"]
    terminal_steps = [item for item in trace["trace"] if item["kind"] == "step"]
    assert terminal_steps
    assert all(item["used_evidence_ids"] == ("used",) for item in terminal_steps)
