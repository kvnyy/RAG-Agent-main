from __future__ import annotations

import hashlib
from typing import Any, Sequence

from .contracts import GenerationOutput


class ApiLanguageModel:
    """Adapt an OpenAI-compatible chat model to the tree-search LM contract."""

    def __init__(self, model: Any, *, supports_logprobs: bool = True):
        self.model = model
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
        del do_sample  # temperature=0 is the OpenAI-compatible greedy path.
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
        self.calls.append(
            {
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
            }
        )
        return GenerationOutput(texts, all_log_probs, prompt_tokens, completion_tokens)

    def _one(self, prompt: str, **kwargs) -> GenerationOutput:
        client = getattr(self.model, "client", None)
        if client is not None and hasattr(client, "chat"):
            return self._openai(client, prompt, **kwargs)
        self.total_api_calls += 1
        # Offline/test models may only expose the platform ChatModelPort.
        text = self.model.generate(
            kwargs["system_prompt"], prompt, max_tokens=kwargs["max_new_tokens"]
        )
        return GenerationOutput([text or ""], [None])

    def _openai(
        self,
        client: Any,
        prompt: str,
        *,
        system_prompt: str,
        max_new_tokens: int,
        temperature: float,
        top_p: float,
        stop: Sequence[str] | None,
        output_log_probs: bool,
    ) -> GenerationOutput:
        messages = []
        if system_prompt:
            messages.append({"role": "system", "content": system_prompt})
        messages.append({"role": "user", "content": prompt})
        request: dict[str, Any] = {
            "model": self.model.model,
            "messages": messages,
            "temperature": temperature,
            "top_p": top_p,
            "max_tokens": max_new_tokens,
        }
        if stop:
            request["stop"] = list(stop)
        include_logprobs = output_log_probs and self.supports_logprobs
        if include_logprobs:
            request["logprobs"] = True
            request["top_logprobs"] = 1
        try:
            self.total_api_calls += 1
            response = client.chat.completions.create(**request)
        except Exception as exc:
            unsupported_status = getattr(exc, "status_code", None) in {400, 404, 422}
            unsupported_type = isinstance(exc, (TypeError, ValueError))
            if not include_logprobs or "logprob" not in str(exc).lower() or not (unsupported_status or unsupported_type):
                raise
            self.supports_logprobs = False
            request.pop("logprobs", None)
            request.pop("top_logprobs", None)
            self.total_api_calls += 1
            response = client.chat.completions.create(**request)
        choice = response.choices[0]
        log_prob = self._choice_logprobs(choice) if include_logprobs else None
        usage = getattr(response, "usage", None)
        return GenerationOutput(
            [choice.message.content or ""],
            [log_prob],
            int(getattr(usage, "prompt_tokens", 0) or 0),
            int(getattr(usage, "completion_tokens", 0) or 0),
        )

    @staticmethod
    def _choice_logprobs(choice: Any) -> list[float] | None:
        payload = getattr(choice, "logprobs", None)
        content = getattr(payload, "content", None) if payload is not None else None
        if not content:
            return None
        return [float(item.logprob) for item in content if getattr(item, "logprob", None) is not None]
