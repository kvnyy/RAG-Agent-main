from __future__ import annotations

import hashlib
import json
from collections.abc import Callable
from copy import deepcopy
from dataclasses import asdict

from ..domain.errors import ConflictError, FencingError, NotFoundError, ValidationError
from ..domain.models import (
    Chunk,
    DocumentStatus,
    IndexStatus,
    IndexVersion,
    IndexVersionSource,
    Role,
    WorkspaceContext,
    utc_now,
)
from ..domain.ports import (
    Bm25IndexPort,
    EmbeddingPort,
    EmbeddingResolverPort,
    JobDispatcherPort,
    ObjectStoragePort,
    RepositoryPort,
    VectorIndexPort,
)
from ..rag.contracts.documents import CanonicalDocument, DocumentBlock
from ..rag.contracts.indexing import IndexInput
from .common import EventWriter, new_id, require_role


class IndexService:
    def __init__(
        self,
        repository: RepositoryPort,
        vector_index: VectorIndexPort,
        embedding: EmbeddingPort,
        dispatcher: JobDispatcherPort,
        events: EventWriter,
        bm25_index: Bm25IndexPort | None = None,
        embedding_resolver: EmbeddingResolverPort | None = None,
        storage: ObjectStoragePort | None = None,
        indexing_pipeline_factory: Callable | None = None,
    ):
        self.repository = repository
        self.vector_index = vector_index
        self.embedding = embedding
        self.dispatcher = dispatcher
        self.events = events
        self.bm25_index = bm25_index
        self.embedding_resolver = embedding_resolver
        self.storage = storage
        self.indexing_pipeline_factory = indexing_pipeline_factory

    def _load_canonical_document(self, version_id: str, workspace_id: str, kb_id: str) -> CanonicalDocument:
        version = self.repository.get_document_version(version_id)
        if version is None or not version.canonical_key or self.storage is None:
            raise ConflictError(f"索引直属 Chunk 需要 CanonicalDocument: {version_id}")
        document = self.repository.get_document(version.document_id, workspace_id)
        if document is None or document.kb_id != kb_id:
            raise NotFoundError("冻结索引输入的文档不存在")
        payload = json.loads(self.storage.get(version.canonical_key).decode("utf-8"))
        blocks = tuple(DocumentBlock(**block) for block in payload.get("blocks", []))
        metadata = {
            **dict(payload.get("metadata") or {}),
            "workspace_id": workspace_id,
            "kb_id": kb_id,
            "document_id": document.id,
            "document_name": document.filename,
        }
        canonical = CanonicalDocument(
            document_version_id=version.id,
            blocks=blocks,
            text=str(payload.get("text", "")),
            metadata=metadata,
            canonical_hash=version.canonical_hash,
            parser_name=str(payload.get("parser_name", version.parser_name or "unknown")),
            parser_version=str(payload.get("parser_version", version.parser_version or "unknown")),
            warnings=tuple(payload.get("warnings", ())),
            schema_version=str(payload.get("schema_version", "1.0")),
        )
        if canonical.canonical_hash != version.canonical_hash:
            raise ConflictError(f"CanonicalDocument 哈希不一致: {version.id}")
        return canonical

    def _run_owned_build(
        self,
        index: IndexVersion,
        sources: list[IndexVersionSource],
        auto_activate: bool,
        fencing_token: int | None,
    ) -> None:
        if self.indexing_pipeline_factory is None:
            raise ConflictError("索引直属 Chunk 未配置 IndexingPipeline")
        if not sources:
            raise ConflictError("索引直属 Chunk 不支持缺少冻结输入的历史 BUILDING 索引")
        ordered_sources = sorted(sources, key=lambda item: item.position)
        documents = tuple(
            self._load_canonical_document(source.document_version_id, index.workspace_id, index.kb_id)
            for source in ordered_sources
        )
        index_input = IndexInput.create(
            [source.document_version_id for source in ordered_sources],
            {source.document_version_id: source.canonical_hash for source in ordered_sources},
            index.profile_snapshot,
        )
        if index_input.input_hash != index.input_hash:
            raise ConflictError("冻结索引配置或输入哈希不一致")
        if fencing_token is not None:
            self.repository.assert_fencing_token(fencing_token, index.id)
        profile = self.repository.get_config_profile(index.profile_id, index.workspace_id)
        result = self.indexing_pipeline_factory(index.profile_snapshot, profile).run(
            index.id, index_input, documents,
        )
        owned_chunks = []
        for item in result.chunks:
            draft = item.draft
            metadata = dict(draft.metadata)
            chunk = Chunk.create_index_owned(
                index_version_id=index.id,
                workspace_id=index.workspace_id,
                kb_id=index.kb_id,
                document_id=str(metadata["document_id"]),
                document_version_id=draft.document_version_id,
                ordinal=draft.ordinal,
                text=draft.text,
                chunker_hash=str(metadata.get("chunker_hash", "")),
                page=draft.page,
                section=draft.section,
                metadata=metadata,
            )
            if chunk.id != item.id:
                raise ConflictError("Chunk、向量与 Manifest 的确定性 ID 不一致")
            owned_chunks.append(chunk)
        if fencing_token is not None:
            self.repository.assert_fencing_token(fencing_token, index.id)
        self.repository.replace_index_chunks(index.id, owned_chunks)
        manifest = asdict(result.manifest)
        manifest.update({
            "chunk_count": len(owned_chunks),
            "embedding_dimensions": next(
                (artifact.dimensions for artifact in result.manifest.artifacts if artifact.kind == "vector"),
                None,
            ),
            "profile": deepcopy(index.profile_snapshot),
            "trace": list(result.trace),
        })
        index.manifest = manifest
        index.status = IndexStatus.READY
        self.repository.save_index_version(index)
        self.events.emit(index.id, "stage.completed", {"stage": "indexing", "progress": 100})
        if auto_activate:
            self.activate(index.id, index.workspace_id, fencing_token=fencing_token)
        self.events.emit(index.id, "run.completed", {"status": "ready", "index_id": index.id})

    def create_build(
        self,
        context: WorkspaceContext,
        kb_id: str,
        profile_id: str | None = None,
        auto_activate: bool = True,
        dispatcher_override: JobDispatcherPort | None = None,
    ) -> IndexVersion:
        require_role(context, Role.EDITOR)
        kb = self.repository.get_knowledge_base(kb_id, context.workspace_id)
        if kb is None:
            raise NotFoundError("知识库不存在")
        documents = [
            item
            for item in self.repository.list_documents(kb_id, context.workspace_id)
            if item.status == DocumentStatus.READY and item.current_version_id
        ]
        if not documents:
            raise ConflictError("知识库中没有已完成解析的文档")
        profile = (
            self.repository.get_config_profile(profile_id, context.workspace_id)
            if profile_id
            else self.repository.get_first_active_profile(context.workspace_id, "index")
        )
        if profile is None or profile.profile_type != "index":
            raise NotFoundError("索引配置不存在")
        documents.sort(key=lambda item: (item.created_at, item.id))
        versions = [item.current_version_id for item in documents if item.current_version_id]
        canonical_hashes = {}
        for version_id in versions:
            version = self.repository.get_document_version(version_id)
            if version is None:
                raise ConflictError(f"文档版本不存在: {version_id}")
            canonical_hashes[version_id] = version.canonical_hash or version.text_hash
        frozen = IndexInput.create(versions, canonical_hashes, deepcopy(profile.config))
        index = IndexVersion(
            id=new_id("idx"),
            workspace_id=context.workspace_id,
            kb_id=kb_id,
            status=IndexStatus.BUILDING,
            profile_id=profile.id,
            profile_snapshot=deepcopy(profile.config),
            input_hash=frozen.input_hash,
            input_source="snapshot",
        )
        sources = [
            IndexVersionSource(index.id, version_id, position, frozen.canonical_hashes[version_id])
            for position, version_id in enumerate(frozen.document_version_ids)
        ]
        payload = {
            "index_id": index.id,
            "workspace_id": context.workspace_id,
            "auto_activate": auto_activate,
            "idempotency_key": f"{index.id}:{index.input_hash}",
        }
        event_id = new_id("out")
        self.repository.create_index_build(index, sources, event_id=event_id, payload=payload)
        (dispatcher_override or self.dispatcher).submit(event_id, "build_index", payload)
        self.repository.mark_outbox_done(event_id)
        return index

    def run_build(
        self, index_id: str, workspace_id: str, auto_activate: bool = True,
        fencing_token: int | None = None,
    ) -> None:
        index = self.repository.get_index_version(index_id, workspace_id)
        if index is None:
            raise NotFoundError("索引版本不存在")
        if index.status in {IndexStatus.READY, IndexStatus.ACTIVE}:
            return
        try:
            if fencing_token is not None:
                self.repository.assert_fencing_token(fencing_token, index.id)
            self.events.emit(index.id, "run.started", {"stage": "indexing", "index_id": index.id})
            profile = self.repository.get_config_profile(index.profile_id, workspace_id)
            embedding = self.embedding_resolver.resolve(profile) if self.embedding_resolver else self.embedding
            self.vector_index.ensure_ready()
            sources = self.repository.list_index_sources(index.id)
            if sources:
                versions = [source.document_version_id for source in sources]
                for source in sources:
                    version = self.repository.get_document_version(source.document_version_id)
                    current_hash = (version.canonical_hash or version.text_hash) if version else ""
                    if current_hash != source.canonical_hash:
                        raise ConflictError(f"冻结索引输入发生变化: {source.document_version_id}")
            else:
                # Compatibility only for legacy BUILDING rows created before frozen sources existed.
                documents = [
                    item for item in self.repository.list_documents(index.kb_id, workspace_id)
                    if item.status == DocumentStatus.READY and item.current_version_id
                ]
                versions = [item.current_version_id for item in documents if item.current_version_id]
            if index.profile_snapshot.get("index_ownership_enabled", False):
                self._run_owned_build(index, sources, auto_activate, fencing_token)
                return
            chunks = self.repository.list_chunks_for_versions(versions)
            if not chunks:
                raise ValidationError("没有可建立索引的文本块")
            total = len(chunks)
            for start in range(0, total, 64):
                batch = chunks[start : start + 64]
                vectors = embedding.embed_texts([item.text for item in batch])
                records = [
                    {
                        "chunk_id": item.id,
                        "workspace_id": item.workspace_id,
                        "kb_id": item.kb_id,
                        "document_id": item.document_id,
                        "document_version_id": item.document_version_id,
                        "text": item.text,
                        "dense_vector": vector,
                    }
                    for item, vector in zip(batch, vectors, strict=False)
                ]
                if fencing_token is not None:
                    self.repository.assert_fencing_token(fencing_token, index.id)
                self.vector_index.upsert(index.id, records)
                progress = min(95, int((start + len(batch)) / total * 90) + 5)
                self.events.emit(
                    index.id,
                    "stage.progress",
                    {
                        "stage": "embedding",
                        "progress": progress,
                        "processed": start + len(batch),
                        "total": total,
                    },
                )
            if fencing_token is not None:
                self.repository.assert_fencing_token(fencing_token, index.id)
            if self.bm25_index is not None:
                self.bm25_index.replace_index(
                    index.id,
                    [
                        {
                            "chunk_id": item.id,
                            "document_version_id": item.document_version_id,
                            "text": item.text,
                        }
                        for item in chunks
                    ],
                )
            manifest_hash = hashlib.sha256(
                "|".join(f"{item.id}:{item.text}" for item in chunks).encode("utf-8")
            ).hexdigest()
            index.manifest = {
                "document_version_ids": versions,
                "canonical_hashes": {source.document_version_id: source.canonical_hash for source in sources},
                "input_hash": index.input_hash,
                "chunk_ids": [item.id for item in chunks],
                "chunk_count": total,
                "content_hash": manifest_hash,
                "embedding_backend": (profile.config if profile else {}).get("embedding_backend", "hash"),
                "embedding_model": (profile.config if profile else {}).get("embedding_model", ""),
                "embedding_dimensions": embedding.dimensions,
                "profile": index.profile_snapshot,
            }
            if fencing_token is not None:
                self.repository.assert_fencing_token(fencing_token, index.id)
            index.status = IndexStatus.READY
            self.repository.save_index_version(index)
            self.events.emit(index.id, "stage.completed", {"stage": "indexing", "progress": 100})
            if auto_activate:
                self.activate(index_id, workspace_id, fencing_token=fencing_token)
            self.events.emit(index.id, "run.completed", {"status": "ready", "index_id": index.id})
        except FencingError:
            raise
        except Exception as exc:
            index.status = IndexStatus.FAILED
            index.error = str(exc)
            self.repository.save_index_version(index)
            self.events.emit(index.id, "error", {"stage": "indexing", "message": str(exc)})
            raise

    def activate(
        self, index_id: str, workspace_id: str, fencing_token: int | None = None,
    ) -> IndexVersion:
        index = self.repository.get_index_version(index_id, workspace_id)
        if index is None:
            raise NotFoundError("索引版本不存在")
        if index.status not in {IndexStatus.READY, IndexStatus.ACTIVE, IndexStatus.SUPERSEDED}:
            raise ConflictError("索引尚未构建完成")
        kb = self.repository.get_knowledge_base(index.kb_id, workspace_id)
        if kb is None:
            raise NotFoundError("知识库不存在")
        if fencing_token is not None:
            self.repository.assert_fencing_token(fencing_token, index.id)
        previous = None
        if kb.active_index_version_id and kb.active_index_version_id != index.id:
            previous = self.repository.get_index_version(kb.active_index_version_id, workspace_id)
            if previous is not None and previous.status == IndexStatus.ACTIVE:
                previous.status = IndexStatus.SUPERSEDED
        index.status = IndexStatus.ACTIVE
        index.activated_at = utc_now()
        kb.active_index_version_id = index.id
        kb.updated_at = utc_now()
        self.repository.activate_index_version(index, previous, kb, fencing_token=fencing_token)
        return index

    def rollback(self, context: WorkspaceContext, kb_id: str, version_id: str) -> IndexVersion:
        require_role(context, Role.EDITOR)
        kb = self.repository.get_knowledge_base(kb_id, context.workspace_id)
        if kb is None:
            raise NotFoundError("知识库不存在")
        return self.activate(version_id, context.workspace_id)
