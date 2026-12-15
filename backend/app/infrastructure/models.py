from __future__ import annotations

import re

from ..domain.errors import DependencyUnavailableError
from .embeddings import lexical_tokens

OVERVIEW_TERMS = {"什么", "讲了", "内容", "概述", "总结", "概括", "主要", "文档", "结构", "模块"}


def _parse_evidence(context: str) -> list[dict[str, object]]:
    matches = list(re.finditer(r"^\[(\d+)\]\s+(.+)$", context, re.MULTILINE))
    blocks: list[dict[str, object]] = []
    for index, match in enumerate(matches):
        start = match.end()
        end = matches[index + 1].start() if index + 1 < len(matches) else len(context)
        header = match.group(2).strip()
        document, _, section = header.partition(" / ")
        text = context[start:end].strip()
        blocks.append(
            {
                "ref": int(match.group(1)),
                "document": document.strip(),
                "section": section.strip(),
                "text": text,
            }
        )
    return blocks


def _question_from_prompt(user_prompt: str) -> str:
    match = re.search(r"问题：(.+?)(?:\n\n要求：|$)", user_prompt, re.DOTALL)
    return match.group(1).strip() if match else ""


def _sentences(text: str) -> list[str]:
    cleaned = re.sub(r"\s+", " ", text)
    parts = re.split(r"(?<=[。！？；])", cleaned)
    return [part.strip(" -\n") for part in parts if len(part.strip()) >= 8]


def _is_overview_question(question: str) -> bool:
    return any(term in question for term in OVERVIEW_TERMS)


def _overview_answer(blocks: list[dict[str, object]]) -> str:
    """中立的概述式抽取：按来源分组，列出各章节要点并绑定引用。"""
    documents = list(dict.fromkeys(str(block["document"]) for block in blocks))
    by_section: dict[str, dict[str, object]] = {}
    for block in blocks:
        section = str(block["section"]) or str(block["document"])
        by_section.setdefault(section, block)
    lines = ["## 概述", f"资料范围：{'、'.join(documents[:4])}"]
    if by_section:
        lines.extend(["", "## 主要内容"])
        for section, block in list(by_section.items())[:8]:
            detail = str(block["text"]).strip()
            if detail.startswith(section):
                detail = detail[len(section):].lstrip(" \n-:：")
            sentences = _sentences(detail)
            summary = sentences[0][:150] if sentences else detail[:150]
            lines.append(f"- {section}：{summary}（引用 [{block['ref']}]）")
    return "\n".join(lines)


def _focused_answer(question: str, blocks: list[dict[str, object]]) -> str:
    """中立的聚焦式抽取：按问题词与证据句的词项重叠排序，无领域规则。"""
    query_terms = set(lexical_tokens(question))
    ranked: list[tuple[float, str, int]] = []
    for block in blocks:
        ref = int(block["ref"])
        text = str(block["text"])
        for sentence in _sentences(text):
            tokens = set(lexical_tokens(sentence))
            overlap = len(query_terms & tokens) / (len(query_terms) or 1)
            if overlap > 0:
                ranked.append((overlap, sentence[:240], ref))
    ranked.sort(key=lambda item: item[0], reverse=True)
    selected: list[tuple[str, int]] = []
    seen: set[str] = set()
    for _, sentence, ref in ranked:
        if sentence in seen:
            continue
        seen.add(sentence)
        selected.append((sentence, ref))
        if len(selected) == 5:
            break
    if not selected:
        return _overview_answer(blocks)
    lines = ["## 直接回答", f"与问题最相关的信息是：{selected[0][0]}（引用 [{selected[0][1]}]）"]
    if len(selected) > 1:
        lines.extend(["", "## 关键依据"])
        lines.extend(f"- {sentence}（引用 [{ref}]）" for sentence, ref in selected[1:])
    return "\n".join(lines)


class ExtractiveChatModel:
    """Deterministic offline model used for tests and first-run local development."""

    def generate(self, system_prompt: str, user_prompt: str, max_tokens: int = 1000) -> str:
        del system_prompt, max_tokens
        marker = "参考内容："
        if marker in user_prompt:
            context = user_prompt.split(marker, 1)[1].split("问题：", 1)[0].strip()
        else:
            context = user_prompt
        blocks = _parse_evidence(context)
        if not blocks:
            return "当前没有足够证据回答这个问题。"
        question = _question_from_prompt(user_prompt)
        if _is_overview_question(question):
            return _overview_answer(blocks)
        return _focused_answer(question, blocks)

    def generate_stream(self, system_prompt: str, user_prompt: str, max_tokens: int = 1000):
        answer = self.generate(system_prompt, user_prompt, max_tokens)
        for start in range(0, len(answer), 48):
            yield answer[start : start + 48]

    def health(self) -> bool:
        return True


class OpenAICompatibleChatModel:
    def __init__(
        self,
        api_key: str,
        base_url: str,
        model: str,
        timeout: int = 60,
        max_retries: int = 2,
    ):
        if not api_key:
            raise DependencyUnavailableError("未配置聊天模型密钥")
        try:
            from openai import OpenAI
        except ImportError as exc:
            raise DependencyUnavailableError("openai 客户端未安装") from exc
        self.model = model
        self.client = OpenAI(
            api_key=api_key,
            base_url=base_url,
            timeout=timeout,
            max_retries=max_retries,
        )

    def generate(self, system_prompt: str, user_prompt: str, max_tokens: int = 1000) -> str:
        response = self.client.chat.completions.create(
            model=self.model,
            messages=[
                {"role": "system", "content": system_prompt},
                {"role": "user", "content": user_prompt},
            ],
            temperature=0.1,
            max_tokens=max_tokens,
        )
        return response.choices[0].message.content or ""

    def generate_stream(self, system_prompt: str, user_prompt: str, max_tokens: int = 1000):
        response = self.client.chat.completions.create(
            model=self.model,
            messages=[
                {"role": "system", "content": system_prompt},
                {"role": "user", "content": user_prompt},
            ],
            temperature=0.1,
            max_tokens=max_tokens,
            stream=True,
        )
        for chunk in response:
            delta = chunk.choices[0].delta.content
            if delta:
                yield delta

    def health(self) -> bool:
        try:
            self.client.models.list()
            return True
        except Exception:
            return False


def create_chat_model(settings):
    if settings.chat_backend.lower() in {"openai", "deepseek", "openai_compatible"}:
        return OpenAICompatibleChatModel(
            api_key=settings.chat_api_key,
            base_url=settings.chat_base_url,
            model=settings.chat_model,
        )
    return ExtractiveChatModel()


class ChatModelAdapter:
    """The only adapter allowed to inspect legacy model implementation details."""

    def __init__(self, model, *, model_id: str = "", timeout_seconds: int = 60):
        self.model = model
        self.model_id = model_id or getattr(model, "model", model.__class__.__name__)
        self.timeout_seconds = timeout_seconds
        self.capabilities = frozenset({"stream", "usage", "cancellation", "timeout"})
        if isinstance(model, OpenAICompatibleChatModel):
            self.capabilities = self.capabilities | {"semantic_planning"}

    def generate(self, request):
        from ..rag.contracts.generation import RawGeneration

        if request.metadata.get("adaptive"):
            return self._generate_adaptive(request)
        text = self.model.generate(request.system_prompt, request.user_prompt, request.max_tokens)
        return RawGeneration(text=text, model=self.model_id, usage={}, streamed=False)

    def _generate_adaptive(self, request):
        """OpenAI-specific options stay in this infrastructure adapter, never in algorithms."""
        from ..rag.contracts.generation import RawGeneration

        metadata = request.metadata
        cancel = metadata.get("cancel")
        if cancel is not None and cancel():
            raise TimeoutError("Chat model request cancelled")
        client = getattr(self.model, "client", None)
        if client is None:
            text = self.model.generate(request.system_prompt, request.user_prompt, request.max_tokens)
            return RawGeneration(text=text or "", model=self.model_id, usage={}, streamed=False)
        messages = []
        if request.system_prompt:
            messages.append({"role": "system", "content": request.system_prompt})
        messages.append({"role": "user", "content": request.user_prompt})
        payload = {
            "model": self.model.model,
            "messages": messages,
            "temperature": float(metadata.get("temperature", 0.0)),
            "top_p": float(metadata.get("top_p", 1.0)),
            "max_tokens": request.max_tokens,
        }
        if metadata.get("stop"):
            payload["stop"] = list(metadata["stop"])
        if metadata.get("logprobs"):
            payload.update({"logprobs": True, "top_logprobs": 1})
        response = client.chat.completions.create(**payload)
        choice = response.choices[0]
        content = getattr(getattr(choice, "logprobs", None), "content", None)
        log_probs = (
            tuple(float(item.logprob) for item in content if getattr(item, "logprob", None) is not None)
            if content else None
        )
        usage = getattr(response, "usage", None)
        if cancel is not None and cancel():
            raise TimeoutError("Chat model request cancelled")
        return RawGeneration(
            text=choice.message.content or "", model=self.model_id,
            usage={
                "prompt_tokens": int(getattr(usage, "prompt_tokens", 0) or 0),
                "completion_tokens": int(getattr(usage, "completion_tokens", 0) or 0),
            }, streamed=False, log_probs=log_probs,
        )

    def generate_stream(self, request, cancel=None):
        for delta in self.model.generate_stream(request.system_prompt, request.user_prompt, request.max_tokens):
            if cancel is not None and cancel():
                raise TimeoutError("Chat model stream cancelled")
            yield delta

    def health(self):
        return bool(self.model.health())
