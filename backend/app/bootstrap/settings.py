from __future__ import annotations

import os
from dataclasses import dataclass
from pathlib import Path

from dotenv import load_dotenv

load_dotenv()


def _bool(name: str, default: bool = False) -> bool:
    return os.getenv(name, str(default)).lower() in {"1", "true", "yes", "on"}


@dataclass(slots=True)
class Settings:
    app_name: str = "Configurable RAG Platform"
    environment: str = ""
    database_url: str = ""
    storage_backend: str = ""
    local_storage_dir: str = ""
    memory_vector_path: str = ""
    bm25_persist_path: str = ""
    minio_endpoint: str = ""
    minio_access_key: str = ""
    minio_secret_key: str = ""
    minio_bucket: str = ""
    vector_backend: str = ""
    qdrant_url: str = ""
    qdrant_collection: str = ""
    qdrant_api_key: str = ""
    embedding_backend: str = ""
    embedding_model: str = ""
    embedding_dimensions: int = 0
    embedding_base_url: str = ""
    embedding_api_key: str = ""
    chat_backend: str = ""
    chat_base_url: str = ""
    chat_model: str = ""
    chat_api_key: str = ""
    reranker_backend: str = ""
    adaptive_rag_reranker_model: str = ""
    adaptive_rag_reranker_device: str = "cpu"
    job_backend: str = ""
    redis_url: str = ""
    auth_mode: str = ""
    dev_workspace_id: str = ""
    dev_workspace_name: str = ""
    cors_origins: tuple[str, ...] = ()
    frontend_url: str = ""
    session_secret: str = ""
    oidc_issuer: str = ""
    oidc_client_id: str = ""
    oidc_client_secret: str = ""
    oidc_redirect_uri: str = ""
    oidc_default_workspace_id: str = ""
    oidc_default_role: str = ""
    auth_jwt_secret: str = ""
    max_upload_bytes: int = 0
    temp_kb_ttl_hours: int = 0
    config_encryption_key: str = ""
    project_root: str = ""
    repository_local_enabled: bool = False
    repository_local_roots: tuple[str, ...] = ()
    repository_work_dir: str = ""
    repository_max_bytes: int = 64 * 1024 * 1024
    repository_max_file_bytes: int = 2 * 1024 * 1024
    repository_max_files: int = 10000
    openwiki_command: str = "openwiki"
    openwiki_package_dir: str = ""
    openwiki_version: str = ""
    openwiki_timeout_seconds: int = 1800
    openwiki_model: str = ""

    @classmethod
    def from_env(cls) -> "Settings":
        project_root = Path(__file__).resolve().parents[3].as_posix()
        origins = tuple(
            item.strip()
            for item in os.getenv("CORS_ORIGINS", "http://localhost:5173,http://127.0.0.1:5173").split(",")
            if item.strip()
        )
        return cls(
            environment=os.getenv("APP_ENV", "development"),
            database_url=os.getenv("DATABASE_URL", f"sqlite:///{project_root}/data/platform.db"),
            storage_backend=os.getenv("STORAGE_BACKEND", "local"),
            local_storage_dir=os.getenv("LOCAL_STORAGE_DIR", f"{project_root}/data/object_store"),
            memory_vector_path=os.getenv(
                "MEMORY_VECTOR_PATH",
                f"{project_root}/data/memory_vectors.json",
            ),
            bm25_persist_path=os.getenv(
                "BM25_PERSIST_PATH",
                f"{project_root}/data/domain_bm25.json",
            ),
            minio_endpoint=os.getenv("MINIO_ENDPOINT", "localhost:9000"),
            minio_access_key=os.getenv("MINIO_ACCESS_KEY", "ragadmin"),
            minio_secret_key=os.getenv("MINIO_SECRET_KEY", "ragadmin123"),
            minio_bucket=os.getenv("MINIO_BUCKET", "rag-files"),
            vector_backend=os.getenv("VECTOR_BACKEND", "memory"),
            qdrant_url=os.getenv("QDRANT_URL", "http://localhost:6333"),
            qdrant_collection=os.getenv("QDRANT_COLLECTION", "rag_chunks"),
            qdrant_api_key=os.getenv("QDRANT_API_KEY", ""),
            embedding_backend=os.getenv("EMBEDDING_BACKEND", "hash"),
            embedding_model=os.getenv("EMBEDDING_MODEL", ""),
            embedding_dimensions=int(os.getenv("EMBEDDING_DIMENSIONS", "384")),
            embedding_base_url=os.getenv("EMBEDDING_BASE_URL", ""),
            embedding_api_key=os.getenv("EMBEDDING_API_KEY", ""),
            chat_backend=os.getenv("CHAT_BACKEND", "extractive"),
            chat_base_url=os.getenv("CHAT_BASE_URL", "https://api.deepseek.com"),
            chat_model=os.getenv("CHAT_MODEL", "deepseek-chat"),
            chat_api_key=os.getenv("CHAT_API_KEY", os.getenv("DEEPSEEK_API_KEY", "")),
            reranker_backend=os.getenv("RERANKER_BACKEND", "lexical"),
            adaptive_rag_reranker_model=os.getenv("ADAPTIVE_RAG_RERANKER_MODEL", ""),
            adaptive_rag_reranker_device=os.getenv("ADAPTIVE_RAG_RERANKER_DEVICE", "cpu"),
            job_backend=os.getenv("JOB_BACKEND", "thread"),
            redis_url=os.getenv("REDIS_URL", "redis://localhost:6379/0"),
            auth_mode=os.getenv("AUTH_MODE", "dev"),
            dev_workspace_id=os.getenv("DEV_WORKSPACE_ID", "workspace-default"),
            dev_workspace_name=os.getenv("DEV_WORKSPACE_NAME", "默认工作区"),
            cors_origins=origins,
            frontend_url=os.getenv("FRONTEND_URL", "http://localhost:5173"),
            session_secret=os.getenv("SESSION_SECRET", "dev-only-session-secret-change-me"),
            oidc_issuer=os.getenv("OIDC_ISSUER", ""),
            oidc_client_id=os.getenv("OIDC_CLIENT_ID", ""),
            oidc_client_secret=os.getenv("OIDC_CLIENT_SECRET", ""),
            oidc_redirect_uri=os.getenv("OIDC_REDIRECT_URI", "http://localhost:8000/api/v1/auth/callback"),
            oidc_default_workspace_id=os.getenv("OIDC_DEFAULT_WORKSPACE_ID", "workspace-default"),
            oidc_default_role=os.getenv("OIDC_DEFAULT_ROLE", "viewer"),
            auth_jwt_secret=os.getenv("AUTH_JWT_SECRET", ""),
            max_upload_bytes=int(os.getenv("MAX_UPLOAD_BYTES", str(200 * 1024 * 1024))),
            temp_kb_ttl_hours=int(os.getenv("TEMP_KB_TTL_HOURS", "24")),
            config_encryption_key=os.getenv("CONFIG_ENCRYPTION_KEY", ""),
            project_root=project_root,
            repository_local_enabled=_bool("REPOSITORY_LOCAL_ENABLED"),
            repository_local_roots=tuple(filter(None, os.getenv("REPOSITORY_LOCAL_ROOTS", "").split(os.pathsep))),
            repository_work_dir=os.getenv("REPOSITORY_WORK_DIR", f"{project_root}/data/repository_projects"),
            repository_max_bytes=int(os.getenv("REPOSITORY_MAX_BYTES", str(64 * 1024 * 1024))),
            repository_max_file_bytes=int(os.getenv("REPOSITORY_MAX_FILE_BYTES", str(2 * 1024 * 1024))),
            repository_max_files=int(os.getenv("REPOSITORY_MAX_FILES", "10000")),
            openwiki_command=os.getenv("OPENWIKI_COMMAND", "openwiki"),
            openwiki_package_dir=os.getenv("OPENWIKI_PACKAGE_DIR", ""),
            openwiki_version=os.getenv("OPENWIKI_VERSION", ""),
            openwiki_timeout_seconds=int(os.getenv("OPENWIKI_TIMEOUT_SECONDS", "1800")),
            openwiki_model=os.getenv("OPENWIKI_MODEL", ""),
        )

    @property
    def is_production(self) -> bool:
        return self.environment.lower() in {"production", "prod"}

    @property
    def upload_limit(self) -> int:
        return self.max_upload_bytes
