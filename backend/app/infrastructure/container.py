from __future__ import annotations

import logging
import threading
from typing import Any

from ..adaptive_rag.executor import AdaptiveRagExecutor
from ..adaptive_rag.retrieval import TransformerCrossEncoder
from ..adaptive_rag.stage import AdaptiveRagStage
from ..application.chat import ChatService
from ..application.common import EventWriter
from ..application.configuration import ConfigService
from ..application.indexing import IndexService
from ..application.knowledge import IngestionService, KnowledgeService
from ..application.operations import JobRunner
from ..bootstrap.settings import Settings
from ..plugins.builtin import build_builtin_stages
from ..plugins.registry import PluginRegistry
from .auth import AuthorizationService, OIDCClient
from .bm25 import PersistentBm25Index
from .database import create_database
from .embeddings import HashEmbedding, LexicalReranker, OpenAIEmbedding, SentenceTransformerEmbedding
from .jobs import CeleryJobDispatcher, ImmediateJobDispatcher, OutboxRelay, ThreadJobDispatcher
from .models import ExtractiveChatModel, OpenAICompatibleChatModel
from .parsing import DocumentParser, chunk_text
from .repositories import SqlAlchemyRepository
from .secrets import SecretCodec
from .storage import LocalObjectStorage, MinioObjectStorage
from .vector import create_vector_index

logger = logging.getLogger(__name__)
_container: "ApplicationContainer | None" = None


def create_embedding(settings: Settings, profile=None, secrets: dict[str, str] | None = None):
    config = profile.config if profile is not None else {}
    backend = str(config.get("embedding_backend", settings.embedding_backend)).lower()
    if backend in {"sentence_transformers", "local"}:
        return SentenceTransformerEmbedding(
            str(config.get("embedding_model") or settings.embedding_model or "paraphrase-multilingual-MiniLM-L12-v2"),
            int(config.get("embedding_dimensions", settings.embedding_dimensions)),
        )
    if backend in {"openai", "compatible", "openai_compatible"}:
        secrets = secrets or {}
        return OpenAIEmbedding(
            api_key=(
                secrets.get("embedding_api_key")
                or secrets.get("api_key")
                or settings.embedding_api_key
            ),
            base_url=(
                config.get("embedding_base_url")
                or settings.embedding_base_url
                or None
            ),
            model=str(config.get("embedding_model") or settings.embedding_model or "text-embedding-3-small"),
            dimensions=int(config.get("embedding_dimensions", settings.embedding_dimensions)),
        )
    return HashEmbedding(int(config.get("embedding_dimensions", settings.embedding_dimensions)))


class ConfiguredEmbeddingResolver:
    def __init__(self, settings: Settings, secret_codec: SecretCodec):
        self.settings = settings
        self.secret_codec = secret_codec
        self._cache = {}

    def resolve(self, profile):
        cache_key = profile.id if profile is not None else "default"
        if cache_key not in self._cache:
            secrets = {
                key: self.secret_codec.decrypt(value)
                for key, value in ((profile.secret_values or {}) if profile is not None else {}).items()
                if value
            }
            self._cache[cache_key] = create_embedding(self.settings, profile, secrets)
        return self._cache[cache_key]


def create_storage(settings: Settings):
    if settings.storage_backend.lower() == "minio":
        return MinioObjectStorage(
            endpoint=settings.minio_endpoint,
            access_key=settings.minio_access_key,
            secret_key=settings.minio_secret_key,
            bucket=settings.minio_bucket,
        )
    return LocalObjectStorage(settings.local_storage_dir)


class ConfiguredChatModelResolver:
    def __init__(self, settings: Settings, secret_codec: SecretCodec):
        self.settings = settings
        self.secret_codec = secret_codec
        self._cache = {}

    def resolve(self, profile):
        if profile is None:
            return self._default()
        if profile.id in self._cache:
            return self._cache[profile.id]
        config = profile.config or {}
        backend = str(config.get("backend", self.settings.chat_backend)).lower()
        if backend not in {"openai", "deepseek", "openai_compatible"}:
            model = ExtractiveChatModel()
        else:
            secrets = {
                key: self.secret_codec.decrypt(value)
                for key, value in (profile.secret_values or {}).items()
                if value
            }
            api_key = secrets.get("api_key") or secrets.get("chat_api_key") or self.settings.chat_api_key
            try:
                model = OpenAICompatibleChatModel(
                    api_key=api_key,
                    base_url=str(config.get("base_url", self.settings.chat_base_url)),
                    model=str(config.get("model", self.settings.chat_model)),
                )
            except Exception as exc:
                logger.warning("模型配置 %s 初始化失败，使用抽取式回答: %s", profile.id, exc)
                model = ExtractiveChatModel()
        self._cache[profile.id] = model
        return model

    def _default(self):
        if "default" in self._cache:
            return self._cache["default"]
        if self.settings.chat_backend.lower() in {"openai", "deepseek", "openai_compatible"}:
            try:
                model = OpenAICompatibleChatModel(
                    api_key=self.settings.chat_api_key,
                    base_url=self.settings.chat_base_url,
                    model=self.settings.chat_model,
                )
            except Exception:
                model = ExtractiveChatModel()
        else:
            model = ExtractiveChatModel()
        self._cache["default"] = model
        return model


class ConfiguredAdaptiveReranker:
    def __init__(self, settings: Settings, lexical_fallback: LexicalReranker):
        self.settings = settings
        self.lexical_fallback = lexical_fallback
        self._cache = {}

    def for_model(self, model_path: str = ""):
        selected = model_path or self.settings.adaptive_rag_reranker_model
        if not selected:
            return self.lexical_fallback
        if selected not in self._cache:
            self._cache[selected] = TransformerCrossEncoder(
                selected,
                self.settings.adaptive_rag_reranker_device,
            )
        return self._cache[selected]


class ApplicationContainer:
    def __init__(self, settings: Settings | None = None):
        self.settings = settings or Settings.from_env()
        self.oidc_client = OIDCClient(self.settings)
        self.authorization = AuthorizationService(self.settings, self.oidc_client)
        engine, session_factory = create_database(self.settings.database_url)
        self.engine = engine
        self.repository = SqlAlchemyRepository(session_factory)
        self.storage = create_storage(self.settings)
        self.secret_codec = SecretCodec(self.settings.config_encryption_key or self.settings.session_secret)
        self.embedding_resolver = ConfiguredEmbeddingResolver(self.settings, self.secret_codec)
        self.embedding = self.embedding_resolver.resolve(None)
        self.vector_index = create_vector_index(self.settings, self.embedding)
        self.vector_index.ensure_ready()
        self.reranker = LexicalReranker()
        self.bm25_index = PersistentBm25Index(self.settings.bm25_persist_path)
        self.bm25_index.ensure_ready()
        adaptive_rag_reranker = ConfiguredAdaptiveReranker(self.settings, self.reranker)
        self.chat_model_resolver = ConfiguredChatModelResolver(
            self.settings,
            self.secret_codec,
        )
        self.registry = PluginRegistry()
        for stage in build_builtin_stages(
            self.repository,
            self.vector_index,
            self.reranker,
            self.chat_model_resolver,
        ):
            self.registry.register_stage(stage)
        self.registry.register_stage(
            AdaptiveRagStage(
                AdaptiveRagExecutor(
                    self.repository,
                    self.vector_index,
                    self.chat_model_resolver,
                    adaptive_rag_reranker,
                    self.embedding_resolver,
                )
            )
        )
        self.registry.discover_entry_points()
        self.events = EventWriter(self.repository)
        self._runner_holder: dict[str, JobRunner] = {}
        self.dispatcher = self._create_dispatcher()
        self.knowledge = KnowledgeService(
            repository=self.repository,
            storage=self.storage,
            dispatcher=self.dispatcher,
            max_upload_bytes=self.settings.max_upload_bytes,
            temp_kb_ttl_hours=self.settings.temp_kb_ttl_hours,
        )
        self.ingestion = IngestionService(
            repository=self.repository,
            storage=self.storage,
            parser=DocumentParser(),
            chunker=chunk_text,
            events=self.events,
        )
        self.indexing = IndexService(
            repository=self.repository,
            vector_index=self.vector_index,
            embedding=self.embedding,
            dispatcher=self.dispatcher,
            events=self.events,
            bm25_index=self.bm25_index,
            embedding_resolver=self.embedding_resolver,
        )
        self.chat = ChatService(
            repository=self.repository,
            dispatcher=self.dispatcher,
            registry=self.registry,
            events=self.events,
        )
        self.runner = JobRunner(
            repository=self.repository,
            ingestion=self.ingestion,
            indexing=self.indexing,
            chat=self.chat,
        )
        self._runner_holder["runner"] = self.runner
        self.config = ConfigService(
            repository=self.repository,
            registry=self.registry,
            secret_codec=self.secret_codec,
        )
        self.outbox = OutboxRelay(self.repository, self.dispatcher)
        self._cleanup_stop = threading.Event()
        self._cleanup_thread: threading.Thread | None = None
        self._bootstrap_data()

    def _create_dispatcher(self):
        backend = self.settings.job_backend.lower()
        if backend == "celery":
            return CeleryJobDispatcher(self.repository)
        if backend == "inline":
            return ImmediateJobDispatcher(
                lambda event_type, payload: self._runner_holder["runner"](event_type, payload),
                self.repository,
            )
        return ThreadJobDispatcher(
            lambda event_type, payload: self._runner_holder["runner"](event_type, payload),
            self.repository,
            max_workers=2 if self.settings.database_url.startswith("sqlite") else 4,
        )

    def _bootstrap_data(self) -> None:
        self.repository.ensure_workspace(
            self.settings.dev_workspace_id,
            self.settings.dev_workspace_name,
        )
        if self.settings.oidc_default_workspace_id:
            self.repository.ensure_workspace(
                self.settings.oidc_default_workspace_id,
                "企业工作区",
            )
        self.config.seed_defaults(self.settings.dev_workspace_id, self.settings)
        if (
            self.settings.oidc_default_workspace_id
            and self.settings.oidc_default_workspace_id != self.settings.dev_workspace_id
        ):
            self.config.seed_defaults(self.settings.oidc_default_workspace_id, self.settings)

    def start_background(self) -> None:
        self.outbox.dispatch_pending()
        if self.settings.job_backend.lower() not in {"inline", "celery"}:
            self.outbox.start()
        self.runner.cleanup_temporary()
        if self._cleanup_thread is None:
            self._cleanup_thread = threading.Thread(
                target=self._cleanup_loop,
                name="temporary-kb-cleanup",
                daemon=True,
            )
            self._cleanup_thread.start()

    def close(self) -> None:
        self._cleanup_stop.set()
        if self._cleanup_thread:
            self._cleanup_thread.join(timeout=1)
        self.outbox.close()
        if hasattr(self.dispatcher, "close"):
            self.dispatcher.close()
        self.engine.dispose()

    def _cleanup_loop(self) -> None:
        while not self._cleanup_stop.wait(3600):
            try:
                self.runner.cleanup_temporary()
            except Exception:
                logger.exception("临时知识库清理失败")

    def capabilities(self) -> dict[str, Any]:
        return {
            "plugins": [
                {
                    "name": item.name,
                    "version": item.version,
                    "contract_version": item.contract_version,
                    "kind": item.kind,
                    "description": item.description,
                }
                for item in self.registry.list_plugins()
            ],
            "domains": ["legal_lease_risk"],
            "vector_backend": self.settings.vector_backend,
            "embedding_backend": self.settings.embedding_backend,
            "chat_backend": self.settings.chat_backend,
            "adaptive_rag_reranker": (
                "cross_encoder" if self.settings.adaptive_rag_reranker_model else "lexical_development_fallback"
            ),
        }


def configure_container(settings: Settings | None = None) -> ApplicationContainer:
    global _container
    if _container is not None:
        _container.close()
    _container = ApplicationContainer(settings)
    return _container


def get_container() -> ApplicationContainer:
    global _container
    if _container is None:
        _container = ApplicationContainer()
    return _container
