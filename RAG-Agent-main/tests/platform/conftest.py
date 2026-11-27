from __future__ import annotations

from pathlib import Path

import pytest
from fastapi.testclient import TestClient

from backend.app.bootstrap.settings import Settings
from backend.app.main import create_app


@pytest.fixture()
def platform_client(tmp_path: Path):
    settings = Settings.from_env()
    settings.environment = "test"
    settings.database_url = f"sqlite:///{(tmp_path / 'platform.db').as_posix()}"
    settings.local_storage_dir = str(tmp_path / "objects")
    settings.memory_vector_path = str(tmp_path / "memory_vectors.json")
    settings.bm25_persist_path = str(tmp_path / "domain_bm25.json")
    settings.storage_backend = "local"
    settings.vector_backend = "memory"
    settings.embedding_backend = "hash"
    settings.chat_backend = "extractive"
    settings.job_backend = "inline"
    settings.auth_mode = "dev"
    settings.dev_workspace_id = "workspace-test"
    settings.dev_workspace_name = "测试工作区"
    settings.oidc_default_workspace_id = "workspace-test"
    settings.session_secret = "test-session-secret"
    settings.config_encryption_key = "test-config-secret"
    app = create_app(settings)
    with TestClient(app) as client:
        yield client
