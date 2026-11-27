from __future__ import annotations

import json
import os
import time
from pathlib import Path

import requests

ROOT = Path(__file__).resolve().parents[1]
API_URL = os.getenv("RAG_API_URL", "http://127.0.0.1:8000").rstrip("/")
API = f"{API_URL}/api/v1"
KB_NAME = "租房合同"

SOURCE_GLOBS = [
    "data/documents/*.txt",
    "data/documents/*.md",
    "data/legal_corpus/01_laws/text/*.txt",
    "data/legal_corpus/02_contract_templates/text/*.txt",
]


def request(method: str, path: str, **kwargs):
    response = requests.request(method, f"{API}{path}", timeout=120, **kwargs)
    if not response.ok:
        raise RuntimeError(f"{method} {path}: HTTP {response.status_code} {response.text}")
    return response.json() if response.content else None


def ensure_knowledge_base() -> dict:
    for item in request("GET", "/knowledge-bases"):
        if item["name"] == KB_NAME and not item["is_temporary"]:
            return item
    return request(
        "POST",
        "/knowledge-bases",
        json={"name": KB_NAME, "description": "租房合同避坑法规、模板与风险样本"},
    )


def ensure_profile(profile_type: str, name: str, config: dict, secrets: dict | None = None) -> dict:
    profiles = request("GET", f"/config-profiles?profile_type={profile_type}")
    matches = [item for item in profiles if item["name"] == name]
    existing = max(matches, key=lambda item: item["version"]) if matches else None
    if existing is None or existing["config"] != config:
        existing = request(
            "POST",
            "/config-profiles",
            json={
                "profile_type": profile_type,
                "name": name,
                "config": config,
                "secrets": secrets or {},
                "activate": False,
            },
        )
    if not existing["is_active"]:
        existing = request("POST", f"/config-profiles/{existing['id']}/activate")
    return existing


def source_files() -> list[Path]:
    files: list[Path] = []
    for pattern in SOURCE_GLOBS:
        files.extend(sorted(ROOT.glob(pattern)))
    by_name: dict[str, Path] = {}
    for path in files:
        by_name.setdefault(path.name, path)
    return list(by_name.values())


def upload_batches(kb_id: str, files: list[Path]) -> dict:
    jobs: list[str] = []
    duplicates = 0
    for start in range(0, len(files), 8):
        batch = files[start : start + 8]
        handles = [("files", (path.name, path.read_bytes(), "text/plain; charset=utf-8")) for path in batch]
        payload = request("POST", f"/knowledge-bases/{kb_id}/documents", files=handles)
        for item in payload["items"]:
            duplicates += int(item["duplicate"])
            if item["job"]:
                jobs.append(item["job"]["id"])
        print(f"uploaded {min(start + len(batch), len(files))}/{len(files)}")

    deadline = time.monotonic() + 180
    pending = set(jobs)
    while pending and time.monotonic() < deadline:
        for job_id in list(pending):
            job = request("GET", f"/ingestion-jobs/{job_id}")
            if job["status"] in {"succeeded", "failed"}:
                pending.remove(job_id)
                if job["status"] == "failed":
                    raise RuntimeError(f"解析任务失败 {job_id}: {job['error']}")
        if pending:
            time.sleep(0.4)
    if pending:
        raise TimeoutError(f"仍有 {len(pending)} 个解析任务未完成")
    return {"jobs": len(jobs), "duplicates": duplicates}


def build_and_activate_index(kb_id: str) -> dict:
    build = request(
        "POST",
        f"/knowledge-bases/{kb_id}/index-builds",
        json={"auto_activate": True},
    )
    deadline = time.monotonic() + 240
    while time.monotonic() < deadline:
        current = request("GET", f"/index-builds/{build['id']}")
        if current["status"] in {"ready", "active"}:
            break
        if current["status"] == "failed":
            raise RuntimeError(f"索引构建失败: {current['error']}")
        time.sleep(0.5)
    else:
        raise TimeoutError("索引构建超时")
    return request("GET", f"/knowledge-bases/{kb_id}")


def ask_example(kb_id: str) -> dict:
    run = request(
        "POST",
        "/chat/runs",
        json={
            "question": "合同约定押金为三个月租金且押金不予退还，有哪些风险、法律依据和修改建议？",
            "scope": {"knowledge_base_ids": [kb_id]},
            "max_context_tokens": 8000,
        },
    )
    deadline = time.monotonic() + 180
    while time.monotonic() < deadline:
        current = request("GET", f"/chat/runs/{run['id']}")
        if current["status"] in {"succeeded", "failed"}:
            return current
        time.sleep(0.4)
    raise TimeoutError("示例问答超时")


def main() -> int:
    index_profile = ensure_profile(
        "index",
        "lease_contract_guard_v1",
        {
            "parser": "auto",
            "chunk_size": 600,
            "chunk_overlap": 120,
            "embedding_backend": "hash",
            "embedding_model": "",
            "embedding_dimensions": 384,
            "sparse_encoder": "lexical_hash",
            "reranker": "lexical",
        },
    )
    retrieval_profile = ensure_profile(
        "retrieval",
        "lease_contract_guard_v1",
        {
            "candidate_k": 40,
            "top_k": 8,
            "fusion": "rrf",
            "rrf_k": 60,
            "max_context_tokens": 8000,
            "minimum_evidence_score": 0.18,
            "relative_score_ratio": 0.55,
            "max_citations": 6,
        },
    )
    prompt_profile = ensure_profile(
        "prompt",
        "lease_contract_guard_v1",
        {
            "system_prompt": (
                "你是租房合同风险审查助手。只依据检索到的法规、官方模板和风险样本回答。"
                "每条结论要区分法律依据、合同风险和修改建议，并用 [编号] 引用资料。"
                "地方规定存在差异时必须明确说明；证据不足时不得臆造法条。"
            ),
            "refusal_policy": "法规或合同依据不足时说明缺少哪些信息，不输出确定的法律结论。",
        },
    )
    domain_profile = ensure_profile(
        "domain",
        "lease_contract_guard_v1",
        {
            "domain_pack": "legal_lease_risk",
            "enabled_capabilities": ["domain.lease_risk_scan"],
        },
    )
    workflow_profile = ensure_profile(
        "workflow",
        "lease_contract_guard_v1",
        {
            "workflow_name": "lease_contract_guard_v1",
            "workflow_template": "router_hybrid_v1",
            "stages": [
                {"type": "query.rewrite", "config": {}},
                {
                    "type": "query.adaptive_classifier",
                    "config": {"multi_hop_trigger_count": 3},
                },
                {
                    "type": "retrieval.adaptive",
                    "config": {
                        "direct_answer_enabled": True,
                        "standard": {"candidate_k": 40},
                        "multi_hop": {
                            "candidate_k": 24,
                            "max_depth": 3,
                            "branch": 3,
                            "max_retrieval_calls": 12,
                            "strategy": "mcts",
                            "mcts_iterations": 2,
                            "exploration_weight": 0.8,
                            "early_stop_threshold": 0.55,
                            "early_stop_patience": 2,
                        },
                    },
                },
                {
                    "type": "ranking.rerank",
                    "config": {
                        "top_k": 8,
                        "minimum_evidence_score": 0.18,
                        "relative_score_ratio": 0.55,
                        "max_citations": 6,
                    },
                },
                {
                    "type": "context.assemble",
                    "config": {
                        "max_context_tokens": 8000,
                        "minimum_evidence_score": 0.18,
                        "max_citations": 6,
                    },
                },
                {"type": "generation.answer", "config": {"max_tokens": 1600}},
                {"type": "validation.citation", "config": {}},
            ],
        },
    )

    kb = ensure_knowledge_base()
    files = source_files()
    upload = upload_batches(kb["id"], files)
    built_kb = build_and_activate_index(kb["id"])
    run = ask_example(kb["id"])
    result = {
        "knowledge_base": {
            "id": built_kb["id"],
            "name": built_kb["name"],
            "active_index_version_id": built_kb["active_index_version_id"],
            "source_files": len(files),
            **upload,
        },
        "profiles": {
            "index": index_profile["id"],
            "retrieval": retrieval_profile["id"],
            "prompt": prompt_profile["id"],
            "domain": domain_profile["id"],
            "workflow": workflow_profile["id"],
        },
        "example_run": {
            "id": run["id"],
            "status": run["status"],
            "answer": run["answer"],
            "citations": [
                {
                    "document": item["document_name"],
                    "section": item["section"],
                    "quote": item["quote"][:160],
                    "score": item["score"],
                }
                for item in run["citations"][:5]
            ],
        },
    }
    print(json.dumps(result, ensure_ascii=False, indent=2))
    return 0 if run["status"] == "succeeded" else 1


if __name__ == "__main__":
    raise SystemExit(main())
