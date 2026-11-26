#!/usr/bin/env python3
"""Build an article-level index from the collected official law texts."""

from __future__ import annotations

import hashlib
import json
import re
from datetime import datetime, timezone
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
CORPUS = ROOT / "data" / "legal_corpus" / "01_laws"
LAW_INDEX = CORPUS / "index.jsonl"
ARTICLE_INDEX = CORPUS / "articles.jsonl"
SNAPSHOT_SUMMARY = ROOT / "data" / "legal_corpus" / "06_manifests" / "snapshot_summary.json"

ARTICLE_RE = re.compile(
    r"^(第[零〇一二三四五六七八九十百千万两]+条)(?:[\s\u3000]+|$)(.*)$"
)
DECISION_ITEM_RE = re.compile(
    r"^([零〇一二三四五六七八九十百千万两]+)、[\s\u3000]*(.*)$"
)
HEADING_RE = re.compile(
    r"^(第[零〇一二三四五六七八九十百千万两]+(编|分编|章|节))[\s\u3000]*(.*)$"
)
DIGITS = {
    "零": 0,
    "〇": 0,
    "一": 1,
    "二": 2,
    "两": 2,
    "三": 3,
    "四": 4,
    "五": 5,
    "六": 6,
    "七": 7,
    "八": 8,
    "九": 9,
}
UNITS = {"十": 10, "百": 100, "千": 1000}
HEADING_RANK = {"编": 1, "分编": 2, "章": 3, "节": 4}


def chinese_number_to_int(value: str) -> int:
    total = 0
    current = 0
    for char in value:
        if char in DIGITS:
            current = DIGITS[char]
        elif char in UNITS:
            total += (current or 1) * UNITS[char]
            current = 0
        else:
            raise ValueError(f"无法解析中文数字: {value}")
    return total + current


def read_jsonl(path: Path) -> list[dict]:
    return [
        json.loads(line)
        for line in path.read_text(encoding="utf-8").splitlines()
        if line.strip()
    ]


def update_hierarchy(hierarchy: list[str], line: str) -> list[str]:
    match = HEADING_RE.match(line)
    if not match:
        return hierarchy
    heading, kind, _ = match.groups()
    rank = HEADING_RANK[kind]
    kept = []
    for existing in hierarchy:
        existing_match = HEADING_RE.match(existing)
        existing_kind = existing_match.group(2) if existing_match else ""
        if HEADING_RANK.get(existing_kind, 99) < rank:
            kept.append(existing)
    kept.append(f"{heading} {line[match.end(1):].strip()}".strip())
    return kept


def parse_law(law: dict) -> list[dict]:
    path = ROOT / law["text_file"]
    lines = [
        line.strip()
        for line in path.read_text(encoding="utf-8").splitlines()
        if line.strip()
    ]
    articles: list[dict] = []
    hierarchy: list[str] = []
    current_article: str | None = None
    current_lines: list[str] = []

    def flush() -> None:
        nonlocal current_article, current_lines
        if not current_lines:
            return
        if current_article is None:
            current_lines = []
            return
        article = current_article
        article_text = "\n".join(current_lines).strip()
        record = {
            "id": f"{law['id']}::{article}",
            "corpus_type": "law_article",
            "law_id": law["id"],
            "law_title": law["title"],
            "article": article,
            "article_num": chinese_number_to_int(
                article.removeprefix("第").removesuffix("条")
            ),
            "heading_path": list(hierarchy),
            "jurisdiction": law["jurisdiction"],
            "authority": law["authority"],
            "promulgated_date": law["promulgated_date"],
            "effective_date": law["effective_date"],
            "status": law["status"],
            "text": article_text,
            "char_count": len(article_text),
            "source_text_file": law["text_file"],
            "source_sha256": law["sha256"],
            "text_sha256": hashlib.sha256(
                article_text.encode("utf-8")
            ).hexdigest(),
        }
        articles.append(record)
        current_article = None
        current_lines = []

    for line in lines:
        article_match = ARTICLE_RE.match(line)
        if article_match:
            flush()
            current_article = article_match.group(1)
            current_lines = [line]
            continue
        decision_match = DECISION_ITEM_RE.match(line)
        if law["category"] == "local_decision" and decision_match:
            flush()
            current_article = f"第{decision_match.group(1)}条"
            current_lines = [
                f"{current_article}\u3000{decision_match.group(2)}"
            ]
            continue
        if HEADING_RE.match(line):
            flush()
            hierarchy = update_hierarchy(hierarchy, line)
            continue
        if current_lines:
            current_lines.append(line)
        else:
            hierarchy = update_hierarchy(hierarchy, line)
    flush()
    return articles


def main() -> None:
    laws = read_jsonl(LAW_INDEX)
    all_articles: list[dict] = []
    for law in laws:
        parsed = parse_law(law)
        if not parsed:
            raise RuntimeError(f"{law['title']} 未解析出条文")
        all_articles.extend(parsed)
        print(f"[OK] {law['title']}: {len(parsed)} articles")

    keys = [(item["law_id"], item["article"]) for item in all_articles]
    if len(keys) != len(set(keys)):
        raise RuntimeError("同一法规内出现重复条号，停止生成索引")

    ARTICLE_INDEX.write_text(
        "\n".join(
            json.dumps(item, ensure_ascii=False, sort_keys=True)
            for item in all_articles
        )
        + "\n",
        encoding="utf-8",
    )
    print(f"完成：{len(all_articles)} 条法规条文 -> {ARTICLE_INDEX}")

    if SNAPSHOT_SUMMARY.exists():
        summary = json.loads(SNAPSHOT_SUMMARY.read_text(encoding="utf-8"))
        summary["article_count"] = len(all_articles)
        summary["article_index_file"] = str(ARTICLE_INDEX.relative_to(ROOT)).replace(
            "\\", "/"
        )
        summary["article_index_generated_at"] = datetime.now(
            timezone.utc
        ).astimezone().isoformat(timespec="seconds")
        SNAPSHOT_SUMMARY.write_text(
            json.dumps(summary, ensure_ascii=False, indent=2) + "\n",
            encoding="utf-8",
        )


if __name__ == "__main__":
    main()
