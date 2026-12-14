from __future__ import annotations

import re

from ...contracts.base import ContractError
from ...contracts.generation import GenerationResult, RawGeneration


class AnswerGenerator:
    def generate(self, prompt, model, *, stream: bool = False, cancel=None) -> RawGeneration:
        if not stream:
            return model.generate(prompt)
        chunks = list(model.generate_stream(prompt, cancel=cancel))
        text = "".join(chunks)
        return RawGeneration(text=text, model=getattr(model, "model_id", "unknown"), usage={"output_characters": len(text)}, streamed=True)


class AnswerParser:
    _reference = re.compile(r"\[([A-Za-z0-9_.:-]+)\]")

    def parse(self, raw: RawGeneration, evidence, context) -> GenerationResult:
        used = []
        for match in self._reference.finditer(raw.text):
            reference = match.group(1)
            if reference.isdigit():
                position = int(reference) - 1
                if position < 0 or position >= len(context.context_evidence_ids):
                    raise ContractError(f"Generation contains unknown evidence reference: {reference}")
                evidence_id = context.context_evidence_ids[position]
            else:
                evidence_id = reference
            if evidence_id not in context.context_evidence_ids:
                raise ContractError(f"Generation contains unknown evidence ID: {evidence_id}")
            if evidence_id not in used:
                used.append(evidence_id)
        result = GenerationResult(
            answer=raw.text, used_evidence_ids=tuple(used), model_usage=raw.usage, streamed=raw.streamed,
        )
        result.validate_against(evidence, context.context_evidence_ids)
        return result
