from __future__ import annotations

from ...contracts.generation import GenerationContext


class DefaultContextBuilder:
    @staticmethod
    def estimate_tokens(text: str) -> int:
        # Conservative deterministic estimator; a model tokenizer can be injected by replacing this component.
        return max(1, (len(text) + 1) // 2)

    def build(self, question, history, evidence, token_budget: int) -> GenerationContext:
        rendered = []
        context_ids = []
        dropped = []
        used_tokens = 0
        for position, candidate in enumerate(evidence.candidates, 1):
            header = f"[{position}] {candidate.document_name or candidate.document_id}"
            if candidate.section:
                header += f" / {candidate.section}"
            if candidate.page:
                header += f" / page {candidate.page}"
            block = f"{header}\n{candidate.text}"
            tokens = self.estimate_tokens(block)
            if rendered and used_tokens + tokens > token_budget:
                dropped.append(candidate.evidence_id)
                continue
            if not rendered and tokens > token_budget:
                # Keep one traceable, truncated evidence item instead of silently exceeding the budget.
                block = block[: max(1, token_budget * 2)]
                tokens = self.estimate_tokens(block)
            rendered.append(block)
            context_ids.append(candidate.evidence_id)
            used_tokens += tokens
        return GenerationContext(
            question=question, history=tuple(history), rendered_context="\n\n".join(rendered),
            context_evidence_ids=tuple(context_ids), token_count=used_tokens,
            dropped_evidence_ids=tuple(dropped),
        )
