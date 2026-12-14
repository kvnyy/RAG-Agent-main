from __future__ import annotations

from dataclasses import dataclass, replace
from typing import Mapping

from ..contracts.base import TraceRecorder


@dataclass(frozen=True, slots=True)
class GenerationOutput:
    result: object
    citations: tuple
    context: object
    trace: tuple[Mapping, ...]


class GenerationPipeline:
    def __init__(self, context_builder, prompt_builder, answer_generator, answer_parser, citation_validator):
        self.context_builder = context_builder
        self.prompt_builder = prompt_builder
        self.answer_generator = answer_generator
        self.answer_parser = answer_parser
        self.citation_validator = citation_validator
        self.tracer = TraceRecorder()

    def run(
        self, question, history, evidence, model, *, prompt_config=None,
        token_budget: int = 6000, stream: bool = False, cancel=None,
        assume_context_used: bool = False,
    ) -> GenerationOutput:
        context = self.context_builder.build(question, history, evidence, token_budget)
        prompt = self.prompt_builder.build(context, prompt_config)
        raw = self.answer_generator.generate(prompt, model, stream=stream, cancel=cancel)
        result = self.answer_parser.parse(raw, evidence, context)
        if assume_context_used:
            result = replace(result, used_evidence_ids=context.context_evidence_ids)
            result.validate_against(evidence, context.context_evidence_ids)
        citations = self.citation_validator.validate(result, evidence)
        if not evidence.candidates and citations:
            raise ValueError("Direct generation cannot emit citations")
        trace = self.tracer.record(
            kind="pipeline", name="generation", version="1.0", config=dict(prompt_config or {}),
            input_count=len(evidence.candidates), output_count=len(citations),
            metadata={"model": getattr(model, "model_id", "unknown"), "streamed": stream},
        )
        return GenerationOutput(result, citations, context, (trace,))
