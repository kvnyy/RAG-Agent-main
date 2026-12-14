from __future__ import annotations

import hashlib
from collections.abc import Sequence
from typing import Any

from ..rag.contracts.generation import PromptRequest
from .contracts import GenerationOutput


class ApiLanguageModel:
    """Adapt ChatModelPort to the sampling contract used by Adaptive algorithms."""

    def __init__(self, model: Any, *, supports_logprobs: bool = True):
        self.model = model
        self.model_id = getattr(model, "model_id", model.__class__.__name__)
        self.capabilities = getattr(model, "capabilities", frozenset())
        self.supports_logprobs = supports_logprobs
        self.calls: list[dict[str, Any]] = []
        self.total_api_calls = 0

    def generate(
        self,
        inputs: Sequence[str],
        *,
        system_prompt: str = "",
        max_new_tokens: int = 512,
        do_sample: bool = False,
        temperature: float = 0.0,
        top_p: float = 1.0,
        num_return_sequences: int = 1,
        stop: Sequence[str] | None = None,
        output_log_probs: bool = False,
    ) -> GenerationOutput:
        del do_sample
        call_start = self.total_api_calls
        texts: list[str] = []
        all_log_probs: list[list[float] | None] = []
        prompt_tokens = 0
        completion_tokens = 0
        for prompt in inputs:
            for _ in range(max(1, num_return_sequences)):
                result = self._one(
                    prompt,
                    system_prompt=system_prompt,
                    max_new_tokens=max_new_tokens,
                    temperature=temperature,
                    top_p=top_p,
                    stop=stop,
                    output_log_probs=output_log_probs,
                )
                texts.append(result.text[0])
                all_log_probs.extend(result.log_prob or [None])
                prompt_tokens += result.prompt_tokens
                completion_tokens += result.completion_tokens
        self.calls.append({
            "api_calls": self.total_api_calls - call_start,
            "input_count": len(inputs),
            "samples_per_input": max(1, num_return_sequences),
            "temperature": temperature,
            "top_p": top_p,
            "max_new_tokens": max_new_tokens,
            "prompt_tokens": prompt_tokens,
            "completion_tokens": completion_tokens,
            "prompt_sha256": hashlib.sha256("\n".join(inputs).encode("utf-8")).hexdigest(),
            "logprobs_requested": output_log_probs,
            "logprobs_returned": any(item is not None for item in all_log_probs),
        })
        return GenerationOutput(texts, all_log_probs, prompt_tokens, completion_tokens)

    def _one(self, prompt: str, **kwargs) -> GenerationOutput:
        self.total_api_calls += 1
        if not hasattr(self.model, "capabilities"):
            # Registered compatibility path for offline legacy fakes only.
            text = self.model.generate(
                kwargs["system_prompt"], prompt, max_tokens=kwargs["max_new_tokens"]
            )
            return GenerationOutput([text or ""], [None])
        metadata = {
            "adaptive": True,
            "temperature": kwargs["temperature"],
            "top_p": kwargs["top_p"],
            "stop": tuple(kwargs["stop"] or ()),
            "logprobs": bool(kwargs["output_log_probs"] and self.supports_logprobs),
        }
        request = PromptRequest(
            system_prompt=kwargs["system_prompt"], user_prompt=prompt,
            max_tokens=kwargs["max_new_tokens"], metadata=metadata,
        )
        try:
            raw = self.model.generate(request)
        except (TypeError, ValueError) as exc:
            if not metadata["logprobs"] or "logprob" not in str(exc).lower():
                raise
            self.supports_logprobs = False
            self.total_api_calls += 1
            request = PromptRequest(
                system_prompt=request.system_prompt, user_prompt=request.user_prompt,
                max_tokens=request.max_tokens, metadata={**metadata, "logprobs": False},
            )
            raw = self.model.generate(request)
        log_probs = list(raw.log_probs) if raw.log_probs is not None else None
        return GenerationOutput(
            [raw.text], [log_probs],
            int(raw.usage.get("prompt_tokens", 0)),
            int(raw.usage.get("completion_tokens", 0)),
        )


class AdaptiveChatModelPort:
    """Expose the sampling adapter through the common GenerationPipeline model port."""

    def __init__(self, language_model: ApiLanguageModel):
        self.language_model = language_model
        self.model_id = language_model.model_id
        self.capabilities = language_model.capabilities

    def generate(self, request):
        from ..rag.contracts.generation import RawGeneration
        metadata = request.metadata
        output = self.language_model.generate(
            [request.user_prompt], system_prompt=request.system_prompt,
            max_new_tokens=request.max_tokens,
            temperature=float(metadata.get("temperature", 0.0)),
            top_p=float(metadata.get("top_p", 1.0)),
        )
        return RawGeneration(
            text=output.text[0] if output.text else "", model=self.model_id,
            usage={"prompt_tokens": output.prompt_tokens, "completion_tokens": output.completion_tokens},
            log_probs=tuple(output.log_prob[0]) if output.log_prob and output.log_prob[0] else None,
        )

    def generate_stream(self, request, cancel=None):
        if cancel is not None and cancel():
            raise TimeoutError("Chat model stream cancelled")
        yield self.generate(request).text

    def health(self):
        return True
