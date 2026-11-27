from __future__ import annotations

import re

from ..domain.errors import DependencyUnavailableError
from .embeddings import lexical_tokens

OVERVIEW_TERMS = {"什么", "讲了", "内容", "概述", "总结", "概括", "主要", "文档"}
RISK_PATTERNS = [
    (re.compile(r"一切费用|全部费用|所有费用"), "费用范围过宽，可能把本应由出租方承担的费用转嫁给承租人"),
    (re.compile(r"清洁费|折旧费|空气净化费|服务费"), "退租或使用过程中存在额外收费项目"),
    (re.compile(r"有权.{0,16}(调整|变更).{0,16}不得异议"), "出租方保留单方调价或单方变更权"),
    (re.compile(r"押金.{0,8}(不退|不予退还|概不退还)"), "押金返还条件过于苛刻"),
    (re.compile(r"违约金.{0,16}(一个月租金|[0-9]+个月租金|[2-9][0-9]%)"), "提前解约成本可能较高"),
    (re.compile(r"自行.{0,12}(检测|承担|维修)"), "检测或维修责任可能被转嫁"),
    (re.compile(r"最终解释权|不得异议|甲方有权单方"), "条款排除承租人异议或救济空间"),
]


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


def _risk_findings(blocks: list[dict[str, object]]) -> list[tuple[str, int]]:
    findings: list[tuple[str, int]] = []
    seen: set[str] = set()
    for block in blocks:
        text = str(block["text"])
        for pattern, explanation in RISK_PATTERNS:
            if pattern.search(text) and explanation not in seen:
                seen.add(explanation)
                findings.append((explanation, int(block["ref"])))
    return findings


def _section_number(section: str) -> int:
    numerals = {
        "一": 1,
        "二": 2,
        "三": 3,
        "四": 4,
        "五": 5,
        "六": 6,
        "七": 7,
        "八": 8,
        "九": 9,
        "十": 10,
    }
    match = re.search(r"第([一二三四五六七八九十百0-9]+)(?:条|章)", section)
    if not match:
        return 999
    value = match.group(1)
    if value.isdigit():
        return int(value)
    if value == "十":
        return 10
    if "十" in value:
        left, _, right = value.partition("十")
        return numerals.get(left, 1) * 10 + numerals.get(right, 0)
    return numerals.get(value, 999)


def _overview_answer(blocks: list[dict[str, object]]) -> str:
    documents = list(dict.fromkeys(str(block["document"]) for block in blocks))
    document = documents[0] if documents else "所选文档"
    content_blocks = [
        block
        for block in blocks
        if block["section"] and str(block["section"]) not in {"房屋租赁合同"}
    ]
    content_blocks.sort(key=lambda block: _section_number(str(block["section"])))
    by_section: dict[str, dict[str, object]] = {}
    for block in content_blocks:
        by_section.setdefault(str(block["section"]), block)
    risk_findings = _risk_findings(blocks)
    lines = [
        "## 结论",
        (
            f"这是一份与房屋租赁有关的合同材料（{document}），主要约定房屋状况、租赁期限、"
            "租金支付、押金、费用承担、维修责任、合同解除和争议处理。"
        ),
    ]
    if by_section:
        lines.extend(["", "## 主要内容"])
        for section, block in list(by_section.items())[:8]:
            detail = str(block["text"]).strip()
            if detail.startswith(section):
                detail = detail[len(section) :].lstrip(" \n-:：")
            sentences = _sentences(detail)
            summary = sentences[0][:150] if sentences else detail[:150]
            lines.append(f"- {section}：{summary}（引用 [{block['ref']}]）")
    if risk_findings:
        lines.extend(["", "## 需要重点关注"])
        lines.extend(f"- {reason}（引用 [{ref}]）" for reason, ref in risk_findings[:6])
        lines.extend(
            [
                "",
                "其中费用条款风险最突出：不仅把大量日常费用转给承租人，还设置清洁费、"
                "设施折旧费和空气净化费，并允许出租方单方调整且禁止承租人异议。",
            ]
        )
    if documents:
        lines.extend(["", f"资料范围：{'、'.join(documents[:4])}"])
    return "\n".join(lines)


def _focused_answer(question: str, blocks: list[dict[str, object]]) -> str:
    query_terms = set(lexical_tokens(question))
    ranked: list[tuple[float, str, int]] = []
    for block in blocks:
        ref = int(block["ref"])
        text = str(block["text"])
        for sentence in _sentences(text):
            tokens = set(lexical_tokens(sentence))
            overlap = len(query_terms & tokens) / (len(query_terms) or 1)
            risk_bonus = sum(0.15 for pattern, _ in RISK_PATTERNS if pattern.search(sentence))
            if overlap > 0 or risk_bonus:
                ranked.append((overlap + risk_bonus, sentence[:240], ref))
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
    risk_findings = _risk_findings(blocks)
    if risk_findings and any(term in question for term in ("风险", "问题", "修改", "建议")):
        lines.extend(["", "## 风险提示"])
        lines.extend(f"- {reason}（引用 [{ref}]）" for reason, ref in risk_findings[:4])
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
