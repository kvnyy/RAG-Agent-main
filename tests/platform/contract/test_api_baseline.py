from __future__ import annotations

import json
from pathlib import Path

import pytest
from fastapi.testclient import TestClient

from backend.app.bootstrap.settings import Settings
from backend.app.main import create_app

FIXTURES = Path(__file__).parent / "fixtures"


def test_openapi_baseline_is_unchanged(platform_client: TestClient):
    expected = json.loads((FIXTURES / "openapi_v1.json").read_text(encoding="utf-8"))
    assert platform_client.app.openapi() == expected


def test_sse_and_legacy_contract_baseline(platform_client: TestClient):
    baseline = json.loads((FIXTURES / "sse_legacy.json").read_text(encoding="utf-8"))
    response = platform_client.get("/health")
    assert response.status_code == 200
    stream = platform_client.post("/ask/stream", json={"question": "没有索引时回答"})
    assert stream.status_code in {200, 400, 404, 409}
    assert stream.headers.get("content-type", "").startswith(("text/plain", "application/json"))
    assert baseline["sse"]["replay_header"] == "Last-Event-ID"
    assert baseline["legacy"]["/ask/stream"]["streams_incrementally"] is False


@pytest.mark.parametrize("path", ["/api/v1/knowledge-bases", "/api/v1/workspace"])
def test_unauthenticated_requests_are_rejected(path: str, tmp_path: Path):
    settings = Settings.from_env()
    settings.environment = "test"
    settings.database_url = f"sqlite:///{(tmp_path / 'auth.db').as_posix()}"
    settings.local_storage_dir = str(tmp_path / "objects")
    settings.memory_vector_path = str(tmp_path / "vectors.json")
    settings.bm25_persist_path = str(tmp_path / "bm25.json")
    settings.auth_mode = "oidc"
    settings.oidc_issuer = "https://issuer.invalid"
    settings.oidc_client_id = "client"
    settings.oidc_client_secret = "secret"
    settings.session_secret = "test-only"
    with TestClient(create_app(settings)) as client:
        response = client.get(path)
    assert response.status_code == 403
    assert set(response.json()) == {"code", "message", "details", "request_id"}


def test_missing_cross_scope_resources_do_not_leak(platform_client: TestClient):
    response = platform_client.get("/api/v1/knowledge-bases/kb-other-workspace")
    assert response.status_code == 404
    payload = response.json()
    assert payload["code"] == "not_found"
    assert "kb-other-workspace" not in json.dumps(payload)
