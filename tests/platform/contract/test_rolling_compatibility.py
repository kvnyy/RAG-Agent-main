from __future__ import annotations

from fastapi.testclient import TestClient

from backend.app.domain.models import Chunk


def test_legacy_shared_chunks_remain_readable_during_phase_b_rolling_window(platform_client: TestClient):
    client = platform_client
    kb_id = client.post("/api/v1/knowledge-bases", json={"name": "Rolling"}).json()["id"]
    upload = client.post(
        f"/api/v1/knowledge-bases/{kb_id}/documents",
        files=[("files", ("legacy.txt", "旧 Worker 发布的共享内容仍可读取。".encode(), "text/plain"))],
    )
    assert upload.status_code == 202
    container = client.app.state.container
    profile = container.repository.get_first_active_profile("workspace-test", "index")
    profile.config = {**profile.config, "index_ownership_enabled": False}
    container.repository.save_config_profile(profile)
    build = client.post(f"/api/v1/knowledge-bases/{kb_id}/index-builds", json={})
    assert build.status_code == 202
    run = client.post("/api/v1/chat/runs", json={
        "question": "共享内容是否可读？", "scope": {"knowledge_base_ids": [kb_id]},
    })
    assert run.status_code == 202
    detail = client.get(f"/api/v1/chat/runs/{run.json()['id']}").json()
    assert detail["status"] == "succeeded"
    versions = client.get(f"/api/v1/knowledge-bases/{kb_id}/index-versions").json()
    assert len(versions) == 1
    assert client.app.openapi()["info"]["title"]


def test_new_worker_cannot_mutate_legacy_rows_when_replacing_owned_chunks(platform_client: TestClient):
    repository = platform_client.app.state.container.repository
    legacy = Chunk("legacy-only", "workspace-test", "kb", "d", "v", 0, "legacy")
    repository.replace_chunks("v", [legacy])
    owned = Chunk.create_index_owned(
        "idx", "workspace-test", "kb", "d", "v", 0, "owned", "chunker",
    )
    repository.replace_index_chunks("idx", [owned])
    repository.replace_index_chunks("idx", [])
    assert repository.get_chunks(["legacy-only"])["legacy-only"].text == "legacy"
