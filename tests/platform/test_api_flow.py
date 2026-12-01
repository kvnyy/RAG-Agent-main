from __future__ import annotations

import json

from fastapi.testclient import TestClient


def _create_kb(client: TestClient, name: str = "产品手册") -> str:
    response = client.post(
        "/api/v1/knowledge-bases",
        json={"name": name, "description": "通用平台测试"},
    )
    assert response.status_code == 201
    return response.json()["id"]


def _upload(client: TestClient, kb_id: str, name: str, text: str):
    return client.post(
        f"/api/v1/knowledge-bases/{kb_id}/documents",
        files=[("files", (name, text.encode("utf-8"), "text/plain"))],
    )


def _build(client: TestClient, kb_id: str):
    response = client.post(
        f"/api/v1/knowledge-bases/{kb_id}/index-builds",
        json={"auto_activate": True},
    )
    assert response.status_code == 202
    return response.json()["id"]


def test_end_to_end_multi_document_question_answering(platform_client: TestClient):
    client = platform_client
    session = client.get("/api/v1/auth/session")
    assert session.status_code == 200
    assert session.json()["role"] == "platform_admin"

    kb_id = _create_kb(client)
    response = client.post(
        f"/api/v1/knowledge-bases/{kb_id}/documents",
        files=[
            ("files", ("guide.txt", "产品标准保修期为两年。电池单独保修一年。".encode(), "text/plain")),
            (
                "files",
                ("policy.md", "# 注册政策\n用户应在购买后 30 日内完成设备注册。".encode(), "text/markdown"),
            ),
        ],
    )
    assert response.status_code == 202
    assert len(response.json()["items"]) == 2

    documents = client.get(f"/api/v1/knowledge-bases/{kb_id}/documents").json()
    assert {item["status"] for item in documents} == {"ready"}

    index_id = _build(client, kb_id)
    kb = client.get(f"/api/v1/knowledge-bases/{kb_id}").json()
    assert kb["active_index_version_id"] == index_id

    response = client.post(
        "/api/v1/chat/runs",
        json={
            "question": "标准保修期和电池保修期分别是多久？",
            "scope": {"knowledge_base_ids": [kb_id], "document_ids": []},
            "session_id": "test-session",
        },
    )
    assert response.status_code == 202
    run_id = response.json()["id"]
    run = client.get(f"/api/v1/chat/runs/{run_id}").json()
    assert run["status"] == "succeeded"
    assert run["generation_mode"] == "local"
    assert run["model_name"] == "本地知识引擎"
    assert run["duration_ms"] is not None
    assert "两年" in run["answer"] or "一年" in run["answer"]
    assert run["citations"]
    assert {item["document_name"] for item in run["citations"]} <= {"guide.txt", "policy.md"}

    events = client.get(
        f"/api/v1/chat/runs/{run_id}/events",
        headers={"Last-Event-ID": "0"},
    )
    assert events.status_code == 200
    assert "event: run.started" in events.text
    assert "event: stage.started" in events.text
    assert "event: retrieval.completed" in events.text
    assert "event: answer.delta" in events.text
    assert "\"duration_ms\":" in events.text
    assert "\"generation_mode\": \"local\"" in events.text
    assert "event: citation" in events.text
    assert "event: run.completed" in events.text
    assert "event: stream.end" in events.text

    followup = client.post(
        "/api/v1/chat/runs",
        json={
            "question": "那电池呢？",
            "scope": {"knowledge_base_ids": [kb_id]},
            "session_id": "test-session",
        },
    )
    assert followup.status_code == 202
    history = client.get("/api/v1/chat/sessions/test-session/runs")
    assert history.status_code == 200
    assert [item["question"] for item in history.json()] == [
        "标准保修期和电池保修期分别是多久？",
        "那电池呢？",
    ]
    assert all(item["answer"] for item in history.json())


def test_document_hash_is_idempotent(platform_client: TestClient):
    client = platform_client
    kb_id = _create_kb(client)
    first = _upload(client, kb_id, "same.txt", "同一份内容")
    second = _upload(client, kb_id, "renamed.txt", "同一份内容")
    assert first.status_code == 202
    assert second.status_code == 202
    first_item = first.json()["items"][0]
    second_item = second.json()["items"][0]
    assert second_item["duplicate"] is True
    assert second_item["job"] is None
    assert second_item["document"]["id"] == first_item["document"]["id"]


def test_index_versions_are_immutable_and_support_rollback(platform_client: TestClient):
    client = platform_client
    kb_id = _create_kb(client)
    _upload(client, kb_id, "v1.txt", "第一版文档：保修期一年。")
    first_index = _build(client, kb_id)

    _upload(client, kb_id, "v2.txt", "第二版补充：延保服务需要单独购买。")
    second_index = _build(client, kb_id)
    versions = client.get(f"/api/v1/knowledge-bases/{kb_id}/index-versions").json()
    assert {item["id"] for item in versions} >= {first_index, second_index}
    assert client.get(f"/api/v1/knowledge-bases/{kb_id}").json()["active_index_version_id"] == second_index

    rollback = client.post(f"/api/v1/knowledge-bases/{kb_id}/index-versions/{first_index}/activate")
    assert rollback.status_code == 200
    assert client.get(f"/api/v1/knowledge-bases/{kb_id}").json()["active_index_version_id"] == first_index


def test_multiple_selected_documents_and_invalid_scope(platform_client: TestClient):
    client = platform_client
    kb_id = _create_kb(client)
    _upload(client, kb_id, "a.txt", "设备 A 的保修期是两年。")
    _upload(client, kb_id, "b.txt", "设备 B 的保修期是三年。")
    ready = client.get(f"/api/v1/knowledge-bases/{kb_id}/documents").json()
    _build(client, kb_id)
    selected = [ready[0]["id"]]
    run = client.post(
        "/api/v1/chat/runs",
        json={
            "question": "所选设备的保修期是多少？",
            "scope": {"knowledge_base_ids": [kb_id], "document_ids": selected},
        },
    )
    assert run.status_code == 202
    assert client.get(f"/api/v1/chat/runs/{run.json()['id']}").json()["status"] == "succeeded"

    invalid = client.post(
        "/api/v1/chat/runs",
        json={
            "question": "测试无效文档",
            "scope": {"knowledge_base_ids": [kb_id], "document_ids": ["doc_missing"]},
        },
    )
    assert invalid.status_code == 409


def test_temporary_attachments_can_be_promoted(platform_client: TestClient):
    client = platform_client
    upload = client.post(
        "/api/v1/temporary-attachments",
        files=[("files", ("temp.txt", "临时文档中的密码有效期是 90 天。".encode(), "text/plain"))],
    )
    assert upload.status_code == 202
    payload = upload.json()
    temp_kb_id = payload["knowledge_base_id"]
    index_id = _build(client, temp_kb_id)
    assert client.get(f"/api/v1/index-builds/{index_id}").json()["status"] in {"ready", "active"}

    promoted = client.post(
        "/api/v1/temporary-attachments/promote",
        json={"temporary_kb_id": temp_kb_id, "target_name": "沉淀后的知识库"},
    )
    assert promoted.status_code == 200
    target_id = promoted.json()["id"]
    promoted_index = _build(client, target_id)
    target = client.get(f"/api/v1/knowledge-bases/{target_id}").json()
    assert target["active_index_version_id"] == promoted_index


def test_config_versions_validation_and_secret_masking(platform_client: TestClient):
    client = platform_client
    workflow = {
        "workflow_name": "test_custom",
        "stages": [
            {"type": "query.rewrite", "config": {}},
            {"type": "retrieval.hybrid", "config": {"candidate_k": 10}},
            {"type": "ranking.rerank", "config": {"top_k": 3}},
            {"type": "context.assemble", "config": {"max_context_tokens": 2000}},
            {"type": "generation.answer", "config": {"max_tokens": 500}},
            {"type": "validation.citation", "config": {}},
        ],
    }
    created = client.post(
        "/api/v1/config-profiles",
        json={
            "profile_type": "workflow",
            "name": "custom",
            "config": workflow,
            "activate": True,
        },
    )
    assert created.status_code == 201
    assert created.json()["is_active"] is True
    assert client.post(f"/api/v1/config-profiles/{created.json()['id']}/validate").json()["valid"] is True
    workflow_profiles = client.get("/api/v1/config-profiles?profile_type=workflow").json()
    assert sum(item["is_active"] for item in workflow_profiles) == 1
    delete_active = client.delete(f"/api/v1/config-profiles/{created.json()['id']}")
    assert delete_active.status_code == 409
    standard = next(item for item in workflow_profiles if item["name"] == "standard_v1")
    assert client.post(f"/api/v1/config-profiles/{standard['id']}/activate").status_code == 200
    assert client.delete(f"/api/v1/config-profiles/{created.json()['id']}").status_code == 204
    remaining = client.get("/api/v1/config-profiles?profile_type=workflow").json()
    assert created.json()["id"] not in {item["id"] for item in remaining}

    model = client.post(
        "/api/v1/config-profiles",
        json={
            "profile_type": "model",
            "name": "private-model",
            "config": {"backend": "openai_compatible", "model": "demo"},
            "secrets": {"api_key": "super-secret"},
        },
    )
    assert model.status_code == 201
    assert model.json()["secret_values"] == {}
    assert model.json()["secret_keys"] == ["api_key"]

    invalid = client.post(
        "/api/v1/config-profiles",
        json={
            "profile_type": "workflow",
            "name": "broken",
            "config": {"stages": [{"type": "not.registered"}]},
        },
    )
    assert invalid.status_code == 422


def test_completed_chat_run_is_idempotent_when_requeued(platform_client: TestClient):
    from backend.app.infrastructure.container import get_container

    client = platform_client
    kb_id = _create_kb(client)
    _upload(client, kb_id, "guide.txt", "产品保修期为两年。")
    _build(client, kb_id)
    run = client.post(
        "/api/v1/chat/runs",
        json={
            "question": "保修期多久？",
            "scope": {"knowledge_base_ids": [kb_id]},
        },
    ).json()
    container = get_container()
    before = len(container.repository.list_run_events(run["id"]))
    container.runner("chat_run", {"run_id": run["id"], "workspace_id": "workspace-test"})
    after = len(container.repository.list_run_events(run["id"]))
    assert after == before


def test_updating_config_creates_and_activates_new_version(platform_client: TestClient):
    client = platform_client
    created = client.post(
        "/api/v1/config-profiles",
        json={
            "profile_type": "retrieval",
            "name": "editable-retrieval",
            "config": {
                "candidate_k": 20,
                "top_k": 6,
                "minimum_evidence_score": 0.18,
                "relative_score_ratio": 0.55,
                "max_citations": 6,
            },
            "activate": True,
        },
    )
    assert created.status_code == 201
    updated = client.put(
        f"/api/v1/config-profiles/{created.json()['id']}",
        json={
            "config": {
                "candidate_k": 35,
                "top_k": 5,
                "minimum_evidence_score": 0.22,
                "relative_score_ratio": 0.6,
                "max_citations": 5,
            },
            "activate": True,
        },
    )
    assert updated.status_code == 200
    assert updated.json()["name"] == "editable-retrieval"
    assert updated.json()["version"] == 2
    assert updated.json()["is_active"] is True
    assert updated.json()["config"]["minimum_evidence_score"] == 0.22
    versions = client.get("/api/v1/config-profiles?profile_type=retrieval").json()
    same_name = [item for item in versions if item["name"] == "editable-retrieval"]
    assert len(same_name) == 2
    assert sum(item["is_active"] for item in same_name) == 1


def test_router_workflow_activates_bounded_multi_hop(platform_client: TestClient):
    client = platform_client
    kb_id = _create_kb(client)
    _upload(client, kb_id, "a.txt", "设备 A 的保修期是两年，服务合同编号为 A-100。")
    _upload(client, kb_id, "b.txt", "A-100 对应的服务网点位于上海。")
    _build(client, kb_id)
    workflow = {
        "workflow_name": "router_hybrid_test",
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
                    "standard": {"candidate_k": 10},
                    "multi_hop": {
                        "candidate_k": 10,
                        "max_depth": 2,
                        "branch": 2,
                        "max_retrieval_calls": 4,
                        "strategy": "mcts",
                        "mcts_iterations": 2,
                    },
                },
            },
            {"type": "ranking.rerank", "config": {"top_k": 5}},
            {"type": "context.assemble", "config": {"max_context_tokens": 3000}},
            {"type": "generation.answer", "config": {"max_tokens": 500}},
            {"type": "validation.citation", "config": {}},
        ],
    }
    profile = client.post(
        "/api/v1/config-profiles",
        json={
            "profile_type": "workflow",
            "name": "router_hybrid_test",
            "config": workflow,
            "activate": True,
        },
    )
    assert profile.status_code == 201
    run = client.post(
        "/api/v1/chat/runs",
        json={
            "question": "设备 A 分别有哪些保修信息，以及服务网点在哪里？",
            "scope": {"knowledge_base_ids": [kb_id]},
        },
    )
    assert run.status_code == 202
    events = client.get(
        f"/api/v1/chat/runs/{run.json()['id']}/events",
        headers={"Last-Event-ID": "0"},
    )
    assert '"route": "multi_hop"' in events.text
    assert '"legacy_label": "Tree-Retrieval"' in events.text
    assert '"search_strategy": "mcts"' in events.text
    assert '"retrieval_calls"' in events.text


def test_legacy_api_surface_remains_available(platform_client: TestClient):
    client = platform_client
    assert client.get("/health").status_code == 200
    response = client.post(
        "/chat",
        json={
            "user_input": "帮我审查合同风险",
            "contract_text": "第一条 押金为三个月租金。第二条 押金不予退还。",
        },
    )
    assert response.status_code == 200
    payload = response.json()
    assert payload["tool_used"] == "legal_lease_risk.scan"
    result = json.loads(payload["answer"])
    assert result["risk_items"]
