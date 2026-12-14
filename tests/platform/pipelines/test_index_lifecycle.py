from __future__ import annotations

import pytest
from fastapi.testclient import TestClient

from backend.app.domain.errors import ConflictError


def create_kb(client):
    return client.post("/api/v1/knowledge-bases", json={"name": "Lifecycle"}).json()["id"]


def upload(client, kb, name, text):
    response = client.post(
        f"/api/v1/knowledge-bases/{kb}/documents",
        files=[("files", (name, text.encode("utf-8"), "text/plain"))],
    )
    assert response.status_code == 202
    return response.json()["items"][0]["document"]


def build(client, kb):
    response = client.post(f"/api/v1/knowledge-bases/{kb}/index-builds", json={})
    assert response.status_code == 202
    return response.json()["id"]


def ask(client, kb, question):
    response = client.post("/api/v1/chat/runs", json={"question": question, "scope": {"knowledge_base_ids": [kb]}})
    assert response.status_code == 202
    return client.get(f"/api/v1/chat/runs/{response.json()['id']}").json()


def test_ab_rollback_hydrates_old_shared_chunks(platform_client: TestClient):
    kb = create_kb(platform_client)
    upload(platform_client, kb, "first.txt", "第一版设备的标准保修期为两年。")
    first = build(platform_client, kb)
    assert "两年" in ask(platform_client, kb, "标准保修期多久？")["answer"]
    upload(platform_client, kb, "second.txt", "第二版补充说明电池保修期为一年。")
    second = build(platform_client, kb)
    assert first != second
    assert platform_client.post(f"/api/v1/knowledge-bases/{kb}/index-versions/{first}/activate").status_code == 200
    rolled_back = ask(platform_client, kb, "标准保修期多久？")
    assert "两年" in rolled_back["answer"]
    versions = platform_client.get(f"/api/v1/knowledge-bases/{kb}/index-versions").json()
    assert next(item for item in versions if item["id"] == second)["status"] == "superseded"
    assert next(item for item in versions if item["id"] == first)["status"] == "active"


def test_published_legacy_chunks_cannot_be_replaced(platform_client: TestClient):
    kb = create_kb(platform_client)
    document = upload(platform_client, kb, "published.txt", "已发布内容不可被原地改写。")
    build(platform_client, kb)
    repository = platform_client.app.state.container.repository
    current = repository.get_document(document["id"], document["workspace_id"])
    version = repository.get_document_version(current.current_version_id)
    with pytest.raises(ConflictError, match="不可原地替换"):
        repository.replace_chunks(version.id, [])
