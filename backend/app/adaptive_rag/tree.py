from __future__ import annotations

import math
import random
from collections import defaultdict
from dataclasses import dataclass, field
from statistics import mean
from typing import Any, Sequence

from ..domain.models import Evidence
from .contracts import AdaptiveRagLanguageModelPort, CrossEncoderRerankerPort, EntailmentPort
from .prompting import (
    TREE_SYSTEM_PROMPT,
    USEFUL_SYSTEM_PROMPT,
    action_prompt,
    retrieve_answer,
    subanswer_prompt,
    usefulness_prompt,
)


@dataclass(frozen=True, slots=True)
class SubResult:
    sub_question: str
    sub_answer: str
    confidence: float


@dataclass(slots=True)
class ActionGroup:
    probability: float
    actions: list[str]


@dataclass(slots=True)
class TreeNode:
    state: list[SubResult] | None
    action: str | None
    parent: "TreeNode | None" = None
    fast_reward: float = 0.0
    fast_reward_details: dict[str, float] = field(default_factory=dict)
    is_terminal: bool = False
    sampling_prob: float = 1.0
    grouped_actions: list[str] = field(default_factory=list)
    evidence_ids: tuple[str, ...] = ()
    children: list["TreeNode"] | None = None
    cum_rewards: list[float] = field(default_factory=list)
    reward: float = field(init=False)
    reward_details: dict[str, float] = field(init=False)
    depth: int = field(init=False)

    def __post_init__(self) -> None:
        self.reward = self.fast_reward
        self.reward_details = {}
        self.depth = self.parent.depth + 1 if self.parent else 0

    @property
    def q(self) -> float:
        if self.state is None:
            return self.fast_reward
        return max(self.cum_rewards) if self.cum_rewards else self.reward


class SortedReranker:
    def __init__(self, scorer: CrossEncoderRerankerPort):
        self.scorer = scorer
        self.calls = 0

    def rank(self, query: str, documents: Sequence[Evidence], top_k: int) -> list[Evidence]:
        if not documents or top_k <= 0:
            return []
        scores = self.scorer.score(query, [item.text for item in documents])
        if len(scores) != len(documents):
            raise ValueError("Reranker score count does not match document count")
        self.calls += 1
        ranked = sorted(zip(documents, scores, strict=True), key=lambda item: item[1], reverse=True)
        result = []
        for item, score in ranked[:top_k]:
            item.score = float(score)
            item.metadata = {**item.metadata, "rerank_score": float(score)}
            result.append(item)
        return result


class TreeSearchConfig:
    def __init__(
        self,
        model: AdaptiveRagLanguageModelPort,
        reranker: SortedReranker,
        entailment: EntailmentPort,
        *,
        n_actions: int = 3,
        depth_limit: int = 3,
        reward_alpha: float = 0.5,
        reward_confidence_default: float = 0.6,
    ):
        self.model = model
        self.reranker = reranker
        self.entailment = entailment
        self.n_actions = n_actions
        self.depth_limit = depth_limit
        self.reward_alpha = reward_alpha
        self.reward_confidence_default = reward_confidence_default
        self.question = ""
        self.entailment_calls = 0

    def get_actions(
        self, state: list[SubResult], documents: Sequence[Evidence]
    ) -> tuple[dict[str, ActionGroup], dict[str, Any]]:
        query = state[-1].sub_question if state else self.question
        top_docs = self.reranker.rank(query, documents, 3)
        at_depth_limit = len(state) + 1 >= self.depth_limit
        prompt = action_prompt(self.question, state, top_docs, at_depth_limit=at_depth_limit)
        count = 1 if at_depth_limit else self.n_actions
        temperature = 0.0 if at_depth_limit else 0.5
        output = self.model.generate(
            [prompt],
            system_prompt=TREE_SYSTEM_PROMPT,
            max_new_tokens=100,
            do_sample=True,
            temperature=temperature,
            top_p=0.95,
            num_return_sequences=count,
            output_log_probs=True,
        )
        actions = [item.strip() for item in output.text if item.strip()]
        overall_prefix = "Now we can answer the question:"
        actions = [
            overall_prefix + " " + self.question
            if at_depth_limit or "Now we can answer" in item or item.lower() == self.question.lower()
            else item
            for item in actions
        ]
        if not actions:
            return {}, {"at_depth_limit": at_depth_limit, "clusters": []}
        probabilities = output.log_prob or [None] * len(actions)
        clusters = self._cluster(actions, probabilities)
        total = sum(len(cluster) for cluster in clusters)
        grouped: dict[str, ActionGroup] = {}
        trace = []
        for cluster in clusters:
            representative, _ = max(
                cluster,
                key=lambda item: mean(item[1]) if item[1] else 0.0,
            )
            members = [action for action, _ in cluster]
            probability = len(cluster) / total
            grouped[representative] = ActionGroup(probability, members)
            trace.append({"representative": representative, "members": members, "probability": probability})
        return grouped, {"at_depth_limit": at_depth_limit, "clusters": trace}

    def _cluster(
        self, actions: list[str], probabilities: list[list[float] | None]
    ) -> list[list[tuple[str, list[float] | None]]]:
        clusters: list[list[tuple[str, list[float] | None]]] = [
            [(actions[0], probabilities[0] if probabilities else None)]
        ]
        for index in range(1, len(actions)):
            action = actions[index]
            probability = probabilities[index] if index < len(probabilities) else None
            for cluster in clusters:
                representative = cluster[0][0]
                forward = self.entailment.classify(representative, action)
                backward = self.entailment.classify(action, representative)
                self.entailment_calls += 2
                if forward == "Entailment" and backward == "Entailment":
                    cluster.append((action, probability))
                    break
            else:
                clusters.append([(action, probability)])
        return clusters

    def fast_reward(self, state: list[SubResult], action: str) -> tuple[float, dict[str, float]]:
        output = self.model.generate(
            [usefulness_prompt(self.question, state, action)],
            system_prompt=USEFUL_SYSTEM_PROMPT,
            max_new_tokens=10,
            do_sample=True,
            temperature=0.01,
            output_log_probs=True,
        )
        text = output.text[0].strip().lower() if output.text else ""
        useful = "yes" in text
        useful_probability = 0.9 if useful else 0.1
        if "yes" not in text and "no" not in text:
            useful_probability = 0.5
        log_probs = output.log_prob[0] if output.log_prob and output.log_prob[0] else None
        if log_probs:
            confidence = min(0.9, max(0.1, math.exp(mean(log_probs[:3]))))
            useful_probability = confidence if useful else 1.0 - confidence
        reward = useful_probability**self.reward_alpha * self.reward_confidence_default ** (
            1.0 - self.reward_alpha
        )
        return reward, {"r_useful": useful_probability}

    def reward(self, r_useful: float, confidence: float) -> tuple[float, dict[str, float]]:
        value = r_useful**self.reward_alpha * confidence ** (1.0 - self.reward_alpha)
        return value, {"r_useful": r_useful, "r_conf": confidence}


class TreeWorldModel:
    def __init__(
        self,
        model: AdaptiveRagLanguageModelPort,
        reranker: SortedReranker,
        *,
        n_confidence: int = 6,
        batch_size: int = 2,
        temperature: float = 0.6,
        early_stop_base: int = 2,
        early_stop_threshold: float = 0.5,
        context_top_k: int = 3,
        seed: int = 42,
    ):
        self.model = model
        self.reranker = reranker
        self.n_confidence = n_confidence
        self.batch_size = batch_size
        self.temperature = temperature
        self.early_stop_base = early_stop_base
        self.early_stop_threshold = early_stop_threshold
        self.context_top_k = context_top_k
        self.random = random.Random(seed)
        self.question = ""

    @staticmethod
    def init_state() -> list[SubResult]:
        return []

    def step(
        self,
        state: list[SubResult],
        action: str,
        grouped_actions: list[str],
        documents: Sequence[Evidence],
    ) -> tuple[list[SubResult], dict[str, float], dict[str, Any]]:
        answers: dict[str, list[tuple[str, tuple[str, ...]]]] = defaultdict(list)
        sampled: list[dict[str, Any]] = []
        last_output = ""
        last_evidence_ids: tuple[str, ...] = ()
        choices = grouped_actions or [action]
        for batch_start in range(0, self.n_confidence, self.early_stop_base):
            batch_end = min(batch_start + self.early_stop_base, self.n_confidence)
            prompts = []
            prompt_evidence_ids: list[tuple[str, ...]] = []
            for start in range(batch_start, batch_end, self.batch_size):
                sample_count = min(self.batch_size, batch_end - start)
                selected_action = self.random.choice(choices)
                top_docs = self.reranker.rank(selected_action, documents, self.context_top_k)
                prompt = subanswer_prompt(self.question, state, selected_action, top_docs)
                evidence_ids = tuple(
                    str(item.metadata.get("evidence_id", item.chunk_id)) for item in top_docs
                )
                prompts.extend([prompt] * sample_count)
                prompt_evidence_ids.extend([evidence_ids] * sample_count)
            if not prompts:
                continue
            output = self.model.generate(
                prompts,
                system_prompt=TREE_SYSTEM_PROMPT,
                max_new_tokens=512,
                do_sample=True,
                temperature=self.temperature,
                top_p=0.95,
            )
            for text, evidence_ids in zip(output.text, prompt_evidence_ids, strict=True):
                text = text.strip()
                last_output = text
                last_evidence_ids = evidence_ids
                if len(text) > 4096:
                    continue
                answer = retrieve_answer(text)
                sampled.append({
                    "raw": text, "answer": answer, "context_evidence_ids": evidence_ids,
                })
                if answer is not None:
                    answers[answer].append((text, evidence_ids))
            if answers:
                ordered = sorted(answers.items(), key=lambda item: len(item[1]), reverse=True)
                confidence_ratio = len(ordered[0][1]) / batch_end
                tied = len(ordered) >= 2 and len(ordered[0][1]) == len(ordered[1][1])
                if confidence_ratio >= self.early_stop_threshold and not tied:
                    break
        if answers:
            ordered = sorted(answers.items(), key=lambda item: len(item[1]), reverse=True)
            selected, used_evidence_ids = ordered[0][1][0]
            confidence = len(ordered[0][1]) / sum(len(items) for items in answers.values())
        else:
            selected = last_output
            used_evidence_ids = last_evidence_ids
            confidence = 0.0
        new_state = [*state, SubResult(action, selected, confidence)]
        trace = {
            "action": action,
            "grouped_actions": choices,
            "samples": sampled,
            "confidence": confidence,
            "answer_counts": {key: len(value) for key, value in answers.items()},
            "context_evidence_ids": used_evidence_ids,
            "used_evidence_ids": used_evidence_ids,
        }
        return new_state, {"confidence": confidence}, trace

    @staticmethod
    def is_terminal(state: list[SubResult]) -> bool:
        return bool(state and "Now we can answer" in state[-1].sub_question)


class MctsSe:
    """Lazy-state MCTS-SE with the original PUCT and max-reward output."""

    def __init__(self, world: TreeWorldModel, config: TreeSearchConfig, *, n_iters: int = 2, w_exp: float = 0.8):
        self.world = world
        self.config = config
        self.n_iters = n_iters
        self.w_exp = w_exp
        self.traces: list[dict[str, Any]] = []

    def search(self, question: str, documents: Sequence[Evidence]) -> dict[str, Any]:
        self.world.question = question
        self.config.question = question
        root = TreeNode(state=self.world.init_state(), action=None)
        for iteration in range(self.n_iters):
            path = self._select(root)
            if not self._at_limit(path[-1]):
                self._expand(path[-1], documents)
                self._simulate(path, documents)
            self._back_propagate(path)
            self.traces.append(
                {
                    "kind": "iteration",
                    "iteration": iteration + 1,
                    "path": [self._node_trace(node) for node in path],
                }
            )
        reward, path = self._max_reward([root])
        if not math.isfinite(reward) or not path[-1].state:
            raise RuntimeError("Tree-MCTS did not reach a terminal answer")
        aggregated, aggregation_scores = self._aggregate(root)
        return {
            "terminal_state": path[-1].state,
            "path": path,
            "cum_reward": reward,
            "aggregated_result": aggregated,
            "aggregation_scores": aggregation_scores,
        }

    def _at_limit(self, node: TreeNode) -> bool:
        return node.is_terminal or node.depth >= self.config.depth_limit

    def _select(self, root: TreeNode) -> list[TreeNode]:
        node = root
        path = []
        while True:
            path.append(node)
            if not node.children or self._at_limit(node):
                return path
            node = max(node.children, key=self._puct)

    def _puct(self, node: TreeNode) -> float:
        parent_visits = len(node.parent.cum_rewards) if node.parent else 0
        return node.q + self.w_exp * node.sampling_prob * math.sqrt(parent_visits) / (
            len(node.cum_rewards) + 1
        )

    def _expand(self, node: TreeNode, documents: Sequence[Evidence]) -> None:
        if node.state is None:
            assert node.parent is not None and node.parent.state is not None and node.action is not None
            node.state, aux, trace = self.world.step(
                node.parent.state, node.action, node.grouped_actions, documents
            )
            node.evidence_ids = tuple(trace.get("used_evidence_ids", ()))
            node.reward, node.reward_details = self.config.reward(
                r_useful=node.fast_reward_details["r_useful"], confidence=aux["confidence"]
            )
            node.is_terminal = self.world.is_terminal(node.state)
            self.traces.append({"kind": "step", **trace, "reward": node.reward})
        if node.is_terminal or node.depth >= self.config.depth_limit:
            return
        assert node.state is not None
        actions, trace = self.config.get_actions(node.state, documents)
        self.traces.append({"kind": "actions", "depth": node.depth, **trace})
        children = []
        for action, group in actions.items():
            fast_reward, details = self.config.fast_reward(node.state, action)
            child = TreeNode(
                state=None,
                action=action,
                parent=node,
                fast_reward=fast_reward,
                fast_reward_details=details,
                sampling_prob=group.probability,
                grouped_actions=group.actions,
            )
            children.append(child)
            self.traces.append(
                {"kind": "fast_reward", "depth": child.depth, "action": action, **details, "reward": fast_reward}
            )
        node.children = children

    def _simulate(self, path: list[TreeNode], documents: Sequence[Evidence]) -> None:
        node = path[-1]
        while True:
            if node.state is None:
                self._expand(node, documents)
            if self._at_limit(node) or not node.children:
                return
            node = max(node.children, key=lambda item: item.fast_reward)
            path.append(node)

    @staticmethod
    def _back_propagate(path: list[TreeNode]) -> float:
        rewards: list[float] = []
        cumulative = -math.inf
        for node in reversed(path):
            rewards.append(node.reward)
            cumulative = mean(reversed(rewards))
            node.cum_rewards.append(cumulative)
        return cumulative

    def _max_reward(self, path: list[TreeNode]) -> tuple[float, list[TreeNode]]:
        current = path[-1]
        if current.is_terminal:
            return mean([node.reward for node in path[1:]] or [0.0]), path
        if current.children is None:
            return -math.inf, path
        visited = [child for child in current.children if child.state is not None]
        if not visited:
            return -math.inf, path
        return max((self._max_reward([*path, child]) for child in visited), key=lambda item: item[0])

    def _aggregate(self, root: TreeNode) -> tuple[str | None, dict[str, float]]:
        scores: dict[str, float] = defaultdict(float)

        def visit(node: TreeNode) -> list[str]:
            if node.state is None:
                return []
            if node.is_terminal:
                answer = retrieve_answer(node.state[-1].sub_answer)
                if answer is not None:
                    scores[answer] += node.reward * len(node.grouped_actions)
                    return [answer]
                return []
            answers = []
            for child in node.children or []:
                answers.extend(visit(child))
            for answer in set(answers):
                scores[answer] += node.reward * len(node.grouped_actions)
            return answers

        visit(root)
        if not scores:
            return None, {}
        return max(scores, key=scores.get), dict(scores)

    @staticmethod
    def _node_trace(node: TreeNode) -> dict[str, Any]:
        return {
            "depth": node.depth,
            "action": node.action,
            "reward": node.reward,
            "fast_reward": node.fast_reward,
            "q": node.q,
            "visits": len(node.cum_rewards),
            "sampling_prob": node.sampling_prob,
            "terminal": node.is_terminal,
            "used_evidence_ids": node.evidence_ids,
        }


class TreeRetrievalGenerator:
    def __init__(
        self,
        model: AdaptiveRagLanguageModelPort,
        reranker: CrossEncoderRerankerPort,
        entailment: EntailmentPort,
        config: dict[str, Any] | None = None,
    ):
        values = config or {}
        sorted_reranker = SortedReranker(reranker)
        self.world = TreeWorldModel(
            model,
            sorted_reranker,
            n_confidence=int(values.get("n_confidence", 6)),
            batch_size=int(values.get("batch_size", 2)),
            temperature=float(values.get("temperature", 0.6)),
            early_stop_base=int(values.get("early_stop_base", 2)),
            early_stop_threshold=float(values.get("early_stop_threshold", 0.5)),
            context_top_k=int(values.get("context_top_k", 3)),
            seed=int(values.get("seed", 42)),
        )
        self.config = TreeSearchConfig(
            model,
            sorted_reranker,
            entailment,
            n_actions=int(values.get("n_actions", 3)),
            depth_limit=int(values.get("depth_limit", 3)),
            reward_alpha=float(values.get("reward_alpha", 0.5)),
            reward_confidence_default=float(values.get("reward_confidence_default", 0.6)),
        )
        self.reranker = sorted_reranker
        self.n_iters = int(values.get("n_iters", 2))
        self.w_exp = float(values.get("w_exp", 0.8))

    def generate(self, question: str, documents: Sequence[Evidence]) -> tuple[str, dict[str, Any]]:
        search = MctsSe(self.world, self.config, n_iters=self.n_iters, w_exp=self.w_exp)
        result = search.search(question, documents)
        terminal = result["terminal_state"]
        full_answer = terminal[-1].sub_answer
        prediction = retrieve_answer(full_answer) or full_answer
        evidence_ids = tuple(dict.fromkeys(
            evidence_id
            for node in result["path"]
            for evidence_id in node.evidence_ids
        ))
        return prediction, {
            "cum_reward": result["cum_reward"],
            "aggregated_result": result["aggregated_result"],
            "aggregation_scores": result["aggregation_scores"],
            "terminal_path": [MctsSe._node_trace(node) for node in result["path"]],
            "context_evidence_ids": evidence_ids,
            "used_evidence_ids": evidence_ids,
            "budget": {"depth_limit": self.config.depth_limit, "n_iters": self.n_iters},
            "trace": search.traces,
            "rerank_calls": self.reranker.calls,
            "entailment_calls": self.config.entailment_calls,
        }

