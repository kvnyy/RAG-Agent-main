from __future__ import annotations

from typing import Any, Sequence

from .contracts import AdaptiveRagLanguageModelPort
from .prompting import conversation_history_text

REWRITE_STRATEGIES = (
    {
        "name": "GeneralSearchRewriting",
        "description": "Rewrite the question into a general query for internet search.",
        "guideline": "Use when question is specific but requires general knowledge.",
    },
    {
        "name": "KeywordRewriting",
        "description": "Extract all keywords from the question and separate them with commas.",
        "guideline": "Use for fact-based questions with clear entities.",
    },
    {
        "name": "PseudoAnswerRewriting",
        "description": "Generate a plausible answer and use it to match real answers from search engine.",
        "guideline": "Use when question expects a factual answer.",
    },
    {
        "name": "CoreContentExtraction",
        "description": "Reduce information, extracting only the most core content.",
        "guideline": "Use for overly verbose questions.",
    },
)
STRATEGY_NAMES = frozenset(item["name"] for item in REWRITE_STRATEGIES)


def rewrite_prompt(question: str, *, history: Sequence[dict[str, str]] = ()) -> str:
    strategy_text = "".join(
        f"\n### {item['name']} ###\n{item['description']}\n" for item in REWRITE_STRATEGIES
    )
    guideline_text = "".join(
        f"{item['name']}: {item['guideline']}\n" for item in REWRITE_STRATEGIES
    )
    names = ", ".join(item["name"] for item in REWRITE_STRATEGIES)
    history_text = conversation_history_text(history)
    history_block = (
        f"### Previous Conversation ###\n{history_text}\n"
        "Resolve pronouns and references in the current question using this context. "
        "Every rewritten query must be self-contained.\n\n"
        if history_text
        else ""
    )
    return f"""### Instruction ###
You will receive a user's question that requires retrieving relevant content through dense passage retrieval to provide an answer. There are now the following {len(REWRITE_STRATEGIES)} rewriting methods, {names}. Based on the characteristics of the query, please select some of the rewriting methods to rewrite the question.

{history_block}
{strategy_text}
### Guidelines ###
{guideline_text}
### Output Format ###
Each output line should list the selected rewriting method, starting with its name followed by the rewritten result.
The final line should explain the selection rationale for these methods and the exclusion of others, beginning with "reason: ".

### Example ###
Question: Which city was the site where the armistice agreement officially ending World War I was signed?
Output:
GeneralSearchRewriting: City where World War I armistice agreement was signed
PseudoAnswerRewriting: The armistice that ended World War I was signed in Compiègne.
CoreContentExtraction: World War I armistice signing city
reason: Selected GeneralSearch for broad retrieval and PseudoAnswer for semantic matching. Omitted Keyword as it would fragment the query.

Begin! Only output the final result without any additional content. Do not generate any other unrelated content.
Question: {question}
Output:"""


def parse_rewritten_queries(text: str, question: str) -> tuple[list[tuple[str, str]], str]:
    selected: list[tuple[str, str]] = []
    rationale = ""
    for line in text.splitlines():
        if line.startswith("reason:"):
            rationale = line[7:].strip()
            break
        if ":" not in line or line.startswith("###"):
            continue
        strategy, rewritten = (part.strip() for part in line.split(":", 1))
        if strategy in STRATEGY_NAMES and rewritten:
            selected.append((strategy, rewritten))
    return selected or [("GeneralSearchRewriting", question)], rationale


class MultiStrategyQueryRewriter:
    def __init__(self, model: AdaptiveRagLanguageModelPort):
        self.model = model

    def rewrite(
        self,
        question: str,
        *,
        history: Sequence[dict[str, str]] = (),
    ) -> tuple[list[tuple[str, str]], dict[str, Any]]:
        output = self.model.generate(
            [rewrite_prompt(question, history=history)],
            system_prompt="",
            max_new_tokens=512,
            temperature=0.0,
            stop=["\n\n", "<|eot_id|>", "</s>"],
        )
        queries, rationale = parse_rewritten_queries(output.text[0], question)
        return queries, {
            "queries": [{"strategy": strategy, "query": query} for strategy, query in queries],
            "rationale": rationale,
            "fallback_used": output.text[0].strip() == "" or not any(
                line.split(":", 1)[0].strip() in STRATEGY_NAMES
                for line in output.text[0].splitlines()
                if ":" in line
            ),
        }
