from __future__ import annotations

import argparse
import hashlib
import json
import platform
import sys
import time
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from backend.app.infrastructure.embeddings import HashEmbedding
from backend.app.infrastructure.parsing import DocumentParser, chunk_text
from backend.app.infrastructure.vector import _cosine


def capture() -> dict:
    samples = [
        ("guide.txt", "设备标准保修期为两年，电池保修期为一年。".encode("utf-8"), "保修期"),
        ("policy.md", "# 保修政策\n标准保修期两年；电池一年。".encode("utf-8"), "电池"),
    ]
    parser = DocumentParser()
    embedder = HashEmbedding(64)
    started = time.perf_counter()
    parsed_count = 0
    chunks = []
    for filename, data, _query in samples:
        parsed = parser.parse(filename, data)
        parsed_count += bool(parsed.text.strip())
        for text, section, page in chunk_text(parsed.text, max_chars=100, overlap=10):
            chunks.append({"text": text, "section": section, "page": page})
    retrieval_started = time.perf_counter()
    query = "标准保修期多久？"
    query_vector = embedder.embed_query(query)
    ranked = sorted(
        chunks,
        key=lambda item: _cosine(query_vector, embedder.embed_query(item["text"])),
        reverse=True,
    )
    retrieval_ms = (time.perf_counter() - retrieval_started) * 1000
    recall = float(bool(ranked and "两年" in ranked[0]["text"]))
    elapsed_ms = (time.perf_counter() - started) * 1000
    fingerprint = hashlib.sha256(
        json.dumps([item["text"] for item in chunks], ensure_ascii=False).encode("utf-8")
    ).hexdigest()
    return {
        "schema_version": "1.0",
        "baseline_kind": "offline_fixed_fake",
        "python": platform.python_version(),
        "configuration": {
            "parser": "DocumentParser",
            "chunker": "chunk_text(max_chars=100,overlap=10)",
            "embedding": "HashEmbedding(64)",
            "model": "none; deterministic retrieval baseline",
            "input_sha256": fingerprint,
        },
        "fixtures": [{"filename": name, "query": query} for name, _data, query in samples],
        "metrics": {
            "documents": len(samples),
            "parse_success_rate": parsed_count / len(samples),
            "chunks": len(chunks),
            "retrieval_recall_at_1": recall,
            "citation_correctness": None,
            "model_calls": 0,
            "retrieval_ms": round(retrieval_ms, 3),
            "total_ms": round(elapsed_ms, 3),
        },
        "unmeasured": [
            "production latency SLO",
            "real model usage/cost",
            "Adaptive routing quality",
            "real infrastructure latency",
        ],
    }


def main() -> None:
    parser = argparse.ArgumentParser(description="Capture an offline, reproducible RAG refactor baseline.")
    parser.add_argument("--out", default="reports/backend_refactor/baseline.json")
    args = parser.parse_args()
    output = Path(args.out)
    output.parent.mkdir(parents=True, exist_ok=True)
    output.write_text(json.dumps(capture(), ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
    print(output)


if __name__ == "__main__":
    main()
