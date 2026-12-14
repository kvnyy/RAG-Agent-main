"""pilot 离线运行器：直接生成 vs 普通 BM25 RAG 两条件。

设计目标（开题第一阶段）：
- 不依赖平台 FastAPI/数据库，直接驱动 code_repo 插件；
- 每次模型调用落盘 usage（输入/输出 token）、检索轮数与定位，形成实验台账；
- 无 CODE_REPO_API_KEY 时进入 dry-run，用占位回答跑通全链路，便于先验证管线。

用法：
    python -m experiments.code_repo.run_pilot --config experiments/code_repo/configs/pilot.yaml
    python -m experiments.code_repo.run_pilot --config ... --dry-run
"""

from __future__ import annotations

import argparse
import json
import os
import time
from dataclasses import asdict, dataclass, field
from pathlib import Path

import yaml

from backend.app.plugins.code_repo.bm25_retriever import CodeBm25Retriever
from backend.app.plugins.code_repo.pack import CodeRepoPack
from backend.app.plugins.code_repo.prompts import CODE_QA_SYSTEM, CODE_QA_USER_TEMPLATE


@dataclass(slots=True)
class CallRecord:
    condition: str
    qid: str
    model: str
    answer: str
    citations: list[str] = field(default_factory=list)
    prompt_tokens: int = 0
    completion_tokens: int = 0
    retrieval_rounds: int = 0
    latency_seconds: float = 0.0
    dry_run: bool = False


def load_config(path: str) -> dict:
    with open(path, encoding="utf-8") as handle:
        return yaml.safe_load(handle)


def build_model(config: dict, dry_run: bool):
    """返回 (callable, model_name, is_dry)。callable(system, user) -> (text, usage)。"""
    if dry_run or not os.getenv("CODE_REPO_API_KEY"):
        def dry_call(system_prompt: str, user_prompt: str) -> tuple[str, dict]:
            return "[dry-run] 未配置 CODE_REPO_API_KEY，管线占位回答", {"prompt_tokens": 0, "completion_tokens": 0}

        return dry_call, config["generation"]["model"], True

    from openai import OpenAI

    client = OpenAI(
        base_url=config["generation"]["base_url"],
        api_key=os.environ["CODE_REPO_API_KEY"],
        timeout=config["generation"].get("timeout_seconds", 60),
        max_retries=config["generation"].get("max_retries", 2),
    )
    model_name = config["generation"]["model"]

    def chat(system_prompt: str, user_prompt: str) -> tuple[str, dict]:
        response = client.chat.completions.create(
            model=model_name,
            temperature=config["generation"].get("temperature", 0.0),
            max_tokens=config["generation"].get("max_tokens", 1000),
            messages=[
                {"role": "system", "content": system_prompt},
                {"role": "user", "content": user_prompt},
            ],
        )
        usage = response.usage
        return (
            response.choices[0].message.content or "",
            {
                "prompt_tokens": getattr(usage, "prompt_tokens", 0),
                "completion_tokens": getattr(usage, "completion_tokens", 0),
            },
        )

    return chat, model_name, False


def run_condition(
    condition: str,
    question: dict,
    kb,
    retriever: CodeBm25Retriever | None,
    chat,
    config: dict,
    is_dry: bool,
) -> CallRecord:
    started = time.perf_counter()
    rounds = 0
    citations: list[str] = []
    if condition == "direct":
        answer, usage = chat(CODE_QA_SYSTEM, f"问题：{question['question']}\n请直接回答。")
    else:
        if retriever is not None:
            hits = retriever.search(question["question"], top_k=config["retrieval"]["top_k"])
            rounds = 1
            blocks = []
            for index, hit in enumerate(hits, 1):
                locator = hit.unit.locator.citation_string()
                citations.append(locator)
                blocks.append(f"[{index}] {locator}\n{hit.unit.text}")
        else:
            blocks = []
        user_prompt = CODE_QA_USER_TEMPLATE.format(
            context="\n\n".join(blocks) or "（无检索结果）",
            question=question["question"],
        )
        answer, usage = chat(CODE_QA_SYSTEM, user_prompt)
    return CallRecord(
        condition=condition,
        qid=question["qid"],
        model=config["generation"]["model"],
        answer=answer,
        citations=citations,
        prompt_tokens=usage["prompt_tokens"],
        completion_tokens=usage["completion_tokens"],
        retrieval_rounds=rounds,
        latency_seconds=round(time.perf_counter() - started, 3),
        dry_run=is_dry,
    )


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--config", required=True)
    parser.add_argument("--questions", default="")
    parser.add_argument("--dry-run", action="store_true")
    args = parser.parse_args()

    config = load_config(args.config)
    questions_path = args.questions or str(Path(__file__).parent / "questions" / "pilot_questions.template.json")
    with open(questions_path, encoding="utf-8") as handle:
        questions = json.load(handle)

    pack = CodeRepoPack()
    kb = pack.build_knowledge_base(
        config["repository"]["local_path"],
        repo=config["repository"]["name"],
        commit_hash=config["repository"]["commit_hash"],
        wiki_root=config["repository"].get("wiki_root") or None,
    )
    try:
        retriever = kb.retriever()
    except ImportError as exc:
        if args.dry_run:
            print(f"[dry-run] {exc}；本次跳过真实检索，仅验证管线")
            retriever = None
        else:
            raise
    chat, _model, is_dry = build_model(config, args.dry_run)

    output_dir = Path(config["experiment"]["output_dir"])
    output_dir.mkdir(parents=True, exist_ok=True)
    run_name = config["experiment"]["name"]
    log_path = output_dir / f"{run_name}.jsonl"

    records = 0
    with open(log_path, "w", encoding="utf-8") as sink:
        for question in questions:
            for condition in config["conditions"]:
                record = run_condition(condition, question, kb, retriever, chat, config, is_dry)
                sink.write(json.dumps(asdict(record), ensure_ascii=False) + "\n")
                records += 1

    manifest_path = output_dir / f"{run_name}.manifest.json"
    with open(manifest_path, "w", encoding="utf-8") as handle:
        json.dump(
            {
                "sources_enabled": kb.sources_enabled,
                "openwiki_reason": kb.openwiki_reason,
                "manifest": kb.manifest.to_dict(),
                "dry_run": is_dry,
                "records": records,
            },
            handle,
            ensure_ascii=False,
            indent=2,
        )
    print(f"pilot 完成：{records} 条记录 -> {log_path}（dry_run={is_dry}）")
    print(f"启用来源：{kb.sources_enabled}；OpenWiki：{kb.openwiki_reason or '已接入/未配置'}")


if __name__ == "__main__":
    main()
