from __future__ import annotations

import logging
import threading
from pathlib import Path
from typing import Any

from ..adaptive_rag.executor import AdaptiveRagExecutor
from ..adaptive_rag.retrieval import DomainDenseRetriever as AdaptiveDenseRetriever
from ..adaptive_rag.retrieval import TransformerCrossEncoder
from ..adaptive_rag.stage import AdaptiveRagStage
from ..application.chat import ChatService
from ..application.common import EventWriter
from ..application.configuration import ConfigService
from ..application.indexing import IndexService
from ..application.knowledge import IngestionService, KnowledgeService
from ..application.operations import JobRunner
from ..application.project_builds import ProjectBuildService
from ..application.projects import ProjectService
from ..application.scope import ScopeResolver
from ..bootstrap.component_registry import ComponentRegistry
from ..bootstrap.settings import Settings
from ..domain.documents import SUPPORTED_EXTENSIONS
from ..domain.errors import DependencyUnavailableError
from ..domain.models import Role, WorkspaceContext
from ..plugins.builtin import build_builtin_stages
from ..plugins.code_repo.keyword_retriever import RepositoryKeywordRetriever
from ..plugins.code_repo.workflow import CodeRepoWorkflow
from ..plugins.registry import LegacyWorkflowAdapter, PluginRegistry, PluginRegistryAdapter
from ..rag.contracts.components import ComponentDescriptor
from ..rag.generation.citations.validator import CitationValidator
from ..rag.generation.context.default import DefaultContextBuilder
from ..rag.generation.generators.default import AnswerGenerator, AnswerParser
from ..rag.generation.pipeline import GenerationPipeline
from ..rag.generation.prompts.default import DefaultPromptBuilder
from ..rag.indexing.chunkers.legacy import LegacyChunker
from ..rag.indexing.enrichers.default import DefaultChunkMetadataEnricher
from ..rag.indexing.manifests.builder import ManifestBuilder
from ..rag.indexing.pipeline import IndexingPipeline
from ..rag.indexing.writers.composite import CompositeIndexWriter
from ..rag.ingestion.metadata.default import DefaultMetadataExtractor
from ..rag.ingestion.normalizers.default import DefaultDocumentNormalizer
from ..rag.ingestion.parsers.registry import ParserRegistry
from ..rag.ingestion.pipeline import IngestionPipeline
from ..rag.ingestion.readers.object_store import ObjectStoreReader as RagObjectStoreReader
from ..rag.retrieval.pipeline import RetrievalPipeline
from ..rag.retrieval.postprocessors.pipeline import PostProcessorPipeline
from ..rag.retrieval.preprocessors.default import DefaultPreProcessor
from ..rag.retrieval.retrievers.dense import DenseRetriever
from ..rag.retrieval.retrievers.lexical import LexicalRetriever
from ..rag.workflows.adaptive import AdaptiveWorkflow
from ..rag.workflows.runtime import PipelineBuilder, WorkflowCatalog, WorkflowRuntime
from ..rag.workflows.standard import StandardWorkflow
from .auth import AuthorizationService, OIDCClient
from .bm25 import PersistentBm25Index
from .database import create_database
from .embeddings import (
    EmbeddingAdapter,
    HashEmbedding,
    LexicalReranker,
    OpenAIEmbedding,
    RerankerAdapter,
    SentenceTransformerEmbedding,
)
from .jobs import CeleryJobDispatcher, ImmediateJobDispatcher, OutboxRelay, ThreadJobDispatcher
from .models import ChatModelAdapter, ExtractiveChatModel, OpenAICompatibleChatModel
from .openwiki_generator import OpenWikiGenerator
from .parsing import DocumentParser, DocumentParserAdapter, chunk_text
from .project_retrieval import ProjectDenseRetriever
from .project_store import SqlProjectStore
from .repositories import RepositoryDocumentReadStore, SqlAlchemyRepository
from .repository_analyzer import RepositoryAnalyzer
from .repository_sources import GitRepositorySource
from .secrets import SecretCodec
from .storage import LocalObjectStorage, MinioObjectStorage, ObjectStoreAdapter
from .vector import VectorStoreAdapter, create_vector_index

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
                if self.settings.is_production:
                    raise DependencyUnavailableError(
                        f"生产聊天模型配置 {profile.id} 初始化失败；拒绝静默降级"
                    ) from exc
                logger.warning("模型配置 %s 初始化失败，显式使用开发抽取式降级: %s", profile.id, exc)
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
            except Exception as exc:
                if self.settings.is_production:
                    raise DependencyUnavailableError("生产默认聊天模型初始化失败；拒绝静默降级") from exc
                logger.warning("默认聊天模型初始化失败，显式使用开发抽取式降级: %s", exc)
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
        self.components = ComponentRegistry()
        self._register_components()
        PluginRegistryAdapter(self.registry, self.components).synchronize()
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
        parser_registry = ParserRegistry()
        parser_registry.register(
            DocumentParserAdapter(DocumentParser()), name="legacy", extensions=set(SUPPORTED_EXTENSIONS),
        )
        self.ingestion_pipeline = IngestionPipeline(
            RagObjectStoreReader(self.storage), parser_registry,
            DefaultMetadataExtractor(), DefaultDocumentNormalizer(),
        )
        self.ingestion = IngestionService(
            repository=self.repository,
            storage=self.storage,
            parser=DocumentParser(),
            chunker=chunk_text,
            events=self.events,
            ingestion_pipeline=self.ingestion_pipeline,
        )
        self.indexing = IndexService(
            repository=self.repository,
            vector_index=self.vector_index,
            embedding=self.embedding,
            dispatcher=self.dispatcher,
            events=self.events,
            bm25_index=self.bm25_index,
            embedding_resolver=self.embedding_resolver,
            storage=self.storage,
            indexing_pipeline_factory=self._create_indexing_pipeline,
        )
        self.document_read_store = RepositoryDocumentReadStore(self.repository)
        vector_store = VectorStoreAdapter(self.vector_index)
        self.indexing_pipeline = IndexingPipeline(
            LegacyChunker(), DefaultChunkMetadataEnricher(),
            CompositeIndexWriter(vector_store, self.bm25_index, EmbeddingAdapter(self.embedding)),
            ManifestBuilder(),
        )
        self.retrieval_pipeline = RetrievalPipeline(
            DefaultPreProcessor(),
            (
                DenseRetriever(vector_store, EmbeddingAdapter(self.embedding), self.document_read_store),
                LexicalRetriever(self.bm25_index, self.document_read_store),
            ),
            PostProcessorPipeline(reranker=RerankerAdapter(self.reranker), candidate_limit=8),
            allow_partial=True,
        )
        self.generation_pipeline = GenerationPipeline(
            DefaultContextBuilder(), DefaultPromptBuilder(), AnswerGenerator(), AnswerParser(), CitationValidator(),
        )
        scope_resolver = ScopeResolver(self.repository)

        def resolve_run_scope(state):
            context = WorkspaceContext(
                workspace_id=state.request.workspace_id, user_id=state.request.user_id, role=Role.VIEWER,
            )
            project = state.config_snapshot.get("project", {})
            if project.get("build_id"):
                return self.projects.resolve_scope(context, project["build_id"])
            return scope_resolver.resolve_run(context, state.request.scope, state.request.question)

        pipeline_builder = PipelineBuilder(
            resolve_run_scope, self.retrieval_pipeline, self.generation_pipeline,
            lambda profile: ChatModelAdapter(self.chat_model_resolver.resolve(profile)),
        )
        adaptive_executor = AdaptiveRagExecutor(
            self.repository, self.vector_index, self.chat_model_resolver, adaptive_rag_reranker,
            self.embedding_resolver,
            retriever=AdaptiveDenseRetriever(
                DenseRetriever(vector_store, EmbeddingAdapter(self.embedding), self.document_read_store)
            ),
            generation_pipeline=self.generation_pipeline,
        )
        # Re-register the composite legacy stage with the same production runtime adapter.
        self.registry.register_stage(AdaptiveRagStage(adaptive_executor))
        self.workflow_catalog = WorkflowCatalog(legacy=LegacyWorkflowAdapter(self.registry))
        self.workflow_catalog.register("standard_v1", StandardWorkflow(pipeline_builder))
        project_retrieval = RetrievalPipeline(
            DefaultPreProcessor(),
            (ProjectDenseRetriever(self.repository, vector_store, self.document_read_store,
                                   lambda index: EmbeddingAdapter(self._project_embedding(index))),
             RepositoryKeywordRetriever(self.document_read_store)),
            PostProcessorPipeline(reranker=RerankerAdapter(self.reranker), candidate_limit=8),
            allow_partial=True,
        )
        project_pipelines = PipelineBuilder(
            resolve_run_scope, project_retrieval, self.generation_pipeline, pipeline_builder.model_port_resolver,
        )
        self.workflow_catalog.register("code_repo_v1", CodeRepoWorkflow(project_pipelines))
        self.workflow_catalog.register("adaptive_rag_domain_v1", AdaptiveWorkflow(adaptive_executor))
        self.workflow_runtime = WorkflowRuntime(self.workflow_catalog, pipeline_builder)
        self.chat = ChatService(
            repository=self.repository,
            dispatcher=self.dispatcher,
            workflow_runtime=self.workflow_runtime,
            events=self.events,
            workflow_catalog=self.workflow_catalog,
        )
        self.project_store = SqlProjectStore(session_factory)
        self.repository_source = GitRepositorySource(
            Path(self.settings.repository_work_dir),
            local_enabled=(self.settings.repository_local_enabled
                           and self.settings.environment.lower() in {"development", "dev", "test"}
                           and self.settings.auth_mode.lower() in {"dev", "disabled"}),
            local_roots=tuple(Path(root) for root in self.settings.repository_local_roots),
            max_bytes=self.settings.repository_max_bytes,
            max_file_bytes=self.settings.repository_max_file_bytes,
            max_files=self.settings.repository_max_files,
        )
        self.documentation_generator = OpenWikiGenerator(
            version=self.settings.openwiki_version, command=self.settings.openwiki_command,
            package_dir=self.settings.openwiki_package_dir,
            model=self.settings.openwiki_model or self.settings.chat_model,
            base_url=self.settings.chat_base_url, api_key=self.settings.chat_api_key,
            timeout=self.settings.openwiki_timeout_seconds,
        )
        inline = ImmediateJobDispatcher(lambda kind, payload: self._runner_holder["runner"](kind, payload))
        self.project_builds = ProjectBuildService(
            self.project_store, self.repository, self.storage, self.repository_source,
            self.documentation_generator, RepositoryAnalyzer(self.repository_source), self.indexing,
            inline, self.events,
        )
        self.projects = ProjectService(
            self.project_store, self.repository, self.repository_source, self.documentation_generator,
            self.dispatcher, self.chat,
        )
        self.runner = JobRunner(
            repository=self.repository,
            ingestion=self.ingestion,
            indexing=self.indexing,
            chat=self.chat,
            project_builds=self.project_builds,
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


    def _create_indexing_pipeline(self, config: dict[str, Any], profile=None) -> IndexingPipeline:
        embedding = create_embedding(
            self.settings,
            type("FrozenIndexProfile", (), {"config": config})(),
            secrets={key: self.secret_codec.decrypt(value) for key, value in
                     ((profile.secret_values or {}) if profile is not None else {}).items() if value},
        )
        vector_store = VectorStoreAdapter(self.vector_index)
        return IndexingPipeline(
            LegacyChunker(), DefaultChunkMetadataEnricher(),
            CompositeIndexWriter(vector_store, self.bm25_index, EmbeddingAdapter(embedding)),
            ManifestBuilder(),
        )

    def _project_embedding(self, index):
        profile = self.repository.get_config_profile(index.profile_id, index.workspace_id)
        secrets = {key: self.secret_codec.decrypt(value) for key, value in
                   ((profile.secret_values or {}) if profile is not None else {}).items() if value}
        return create_embedding(
            self.settings, type("FrozenIndexProfile", (), {"config": index.profile_snapshot})(), secrets,
        )

    def _register_components(self) -> None:
        registrations = [
            (ComponentDescriptor("parser", "legacy", "1.0", "1.0"),
             lambda _config: DocumentParserAdapter(DocumentParser())),
            (ComponentDescriptor("reader", "object_store", "1.0", "1.0"),
             lambda _config: RagObjectStoreReader(self.storage)),
            (ComponentDescriptor("chat_model", "default", "1.0", "1.0"),
             lambda _config: ChatModelAdapter(self.chat_model_resolver.resolve(None))),
            (ComponentDescriptor("embedding", "default", "1.0", "1.0"),
             lambda _config: EmbeddingAdapter(self.embedding)),
            (ComponentDescriptor("reranker", "lexical", "1.0", "1.0"),
             lambda _config: RerankerAdapter(self.reranker, production=self.settings.is_production)),
            (ComponentDescriptor("vector_store", "default", "1.0", "1.0"),
             lambda _config: VectorStoreAdapter(self.vector_index)),
            (ComponentDescriptor("lexical_index", "bm25", "1.0", "1.0"),
             lambda _config: self.bm25_index),
            (ComponentDescriptor("object_store", "default", "1.0", "1.0"),
             lambda _config: ObjectStoreAdapter(self.storage)),
            (ComponentDescriptor("document_read_store", "repository", "1.0", "1.0"),
             lambda _config: RepositoryDocumentReadStore(self.repository)),
        ]
        for descriptor, factory in registrations:
            self.components.register(descriptor, factory)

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
            "domains": ["code_repo"],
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
