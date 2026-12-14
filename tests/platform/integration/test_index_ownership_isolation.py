from __future__ import annotations

from fastapi.testclient import TestClient


def upload(client: TestClient, kb_id: str, text: str):
    response = client.post(
        f"/api/v1/knowledge-bases/{kb_id}/documents",
        files=[("files", ("manual.txt", text.encode("utf-8"), "text/plain"))],
    )
    assert response.status_code == 202


def profile(client: TestClient, name: str, chunk_size: int):
    response = client.post("/api/v1/config-profiles", json={
        "profile_type": "index", "name": name, "config": {
            "parser": "auto", "chunk_size": chunk_size, "chunk_overlap": 20,
            "embedding_backend": "hash", "embedding_dimensions": 384,
            "index_ownership_enabled": True, "allow_multiple_configurations": True,
        },
    })
    assert response.status_code == 201, response.text
    return response.json()["id"]


def build(client: TestClient, kb_id: str, profile_id: str):
    response = client.post(
        f"/api/v1/knowledge-bases/{kb_id}/index-builds",
        json={"profile_id": profile_id, "auto_activate": True},
    )
    assert response.status_code == 202, response.text
    return response.json()["id"]


def test_same_canonical_document_has_isolated_owned_chunks_and_rollback(platform_client: TestClient):
    client = platform_client
    kb_id = client.post("/api/v1/knowledge-bases", json={"name": "Owned chunks"}).json()["id"]
    text = "设备保修条款。" + "详细保修说明。" * 180
    upload(client, kb_id, text)
    small = profile(client, "small", 100)
    large = profile(client, "large", 400)
    first = build(client, kb_id, small)
    second = build(client, kb_id, large)
    container = client.app.state.container
    repository = container.repository
    first_chunks = repository.list_index_chunks(first)
    second_chunks = repository.list_index_chunks(second)
    assert len(first_chunks) > len(second_chunks)
    assert {item.id for item in first_chunks}.isdisjoint({item.id for item in second_chunks})
    assert {item.index_version_id for item in first_chunks} == {first}
    assert {item.index_version_id for item in second_chunks} == {second}
    first_manifest = repository.get_index_version(first, "workspace-test").manifest
    second_manifest = repository.get_index_version(second, "workspace-test").manifest
    assert set(first_manifest["chunk_ids"]).isdisjoint(second_manifest["chunk_ids"])
    assert container.vector_index.search_dense("保修", [first], [first_chunks[0].document_version_id], limit=100)
    assert container.vector_index.search_dense("保修", [second], [second_chunks[0].document_version_id], limit=100)
    assert container.bm25_index.count(first) == len(first_chunks)
    assert container.bm25_index.count(second) == len(second_chunks)
    for index_id in (first, second, first):
        response = client.post(f"/api/v1/knowledge-bases/{kb_id}/index-versions/{index_id}/activate")
        assert response.status_code == 200
        run = client.post("/api/v1/chat/runs", json={
            "question": "设备保修条款是什么？", "scope": {"knowledge_base_ids": [kb_id]},
        })
        assert run.status_code == 202, run.text
        detail = client.get(f"/api/v1/chat/runs/{run.json()['id']}").json()
        assert detail["status"] == "succeeded"
        assert detail["citations"]
        owner = repository.get_chunks([detail["citations"][0]["chunk_id"]])[detail["citations"][0]["chunk_id"]]
        assert owner.index_version_id == index_id
