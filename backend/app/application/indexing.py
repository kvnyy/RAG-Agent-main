from __future__ import annotations

import hashlib

from ..domain.errors import ConflictError, NotFoundError, ValidationError
from ..domain.models import (
    DocumentStatus,
    IndexStatus,
    IndexVersion,
    Role,
    WorkspaceContext,
    utc_now,
)
from ..domain.ports import (
    Bm25IndexPort,
    EmbeddingPort,
    EmbeddingResolverPort,
    JobDispatcherPort,
    RepositoryPort,
    VectorIndexPort,
)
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
    ):
        self.repository = repository
        self.vector_index = vector_index
        self.embedding = embedding
        self.dispatcher = dispatcher
        self.events = events
        self.bm25_index = bm25_index
        self.embedding_resolver = embedding_resolver

    def create_build(
        self,
        context: WorkspaceContext,
        kb_id: str,
        profile_id: str | None = None,
        auto_activate: bool = True,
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
        index = IndexVersion(
            id=new_id("idx"),
            workspace_id=context.workspace_id,
            kb_id=kb_id,
            status=IndexStatus.BUILDING,
            profile_id=profile.id,
            profile_snapshot=profile.config,
        )
        self.repository.save_index_version(index)
        payload = {
            "index_id": index.id,
            "workspace_id": context.workspace_id,
            "auto_activate": auto_activate,
        }
        event_id = new_id("out")
        self.repository.append_outbox(event_id, "build_index", payload)
        self.dispatcher.submit(event_id, "build_index", payload)
        self.repository.mark_outbox_done(event_id)
        return index

    def run_build(self, index_id: str, workspace_id: str, auto_activate: bool = True) -> None:
        index = self.repository.get_index_version(index_id, workspace_id)
        if index is None:
            raise NotFoundError("索引版本不存在")
        if index.status in {IndexStatus.READY, IndexStatus.ACTIVE}:
            return
        try:
            self.events.emit(index.id, "run.started", {"stage": "indexing", "index_id": index.id})
            profile = self.repository.get_config_profile(index.profile_id, workspace_id)
            embedding = self.embedding_resolver.resolve(profile) if self.embedding_resolver else self.embedding
            self.vector_index.ensure_ready()
            documents = [
                item
                for item in self.repository.list_documents(index.kb_id, workspace_id)
                if item.status == DocumentStatus.READY and item.current_version_id
            ]
            versions = [item.current_version_id for item in documents if item.current_version_id]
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
                "chunk_count": total,
                "content_hash": manifest_hash,
                "embedding_backend": (profile.config if profile else {}).get("embedding_backend", "hash"),
                "embedding_model": (profile.config if profile else {}).get("embedding_model", ""),
                "embedding_dimensions": embedding.dimensions,
                "profile": index.profile_snapshot,
            }
            index.status = IndexStatus.READY
            self.repository.save_index_version(index)
            self.events.emit(index.id, "stage.completed", {"stage": "indexing", "progress": 100})
            if auto_activate:
                self.activate(index_id, workspace_id)
            self.events.emit(index.id, "run.completed", {"status": "ready", "index_id": index.id})
        except Exception as exc:
            index.status = IndexStatus.FAILED
            index.error = str(exc)
            self.repository.save_index_version(index)
            self.events.emit(index.id, "error", {"stage": "indexing", "message": str(exc)})
            raise

    def activate(self, index_id: str, workspace_id: str) -> IndexVersion:
        index = self.repository.get_index_version(index_id, workspace_id)
        if index is None:
            raise NotFoundError("索引版本不存在")
        if index.status not in {IndexStatus.READY, IndexStatus.ACTIVE}:
            raise ConflictError("索引尚未构建完成")
        kb = self.repository.get_knowledge_base(index.kb_id, workspace_id)
        if kb is None:
            raise NotFoundError("知识库不存在")
        if kb.active_index_version_id and kb.active_index_version_id != index.id:
            previous = self.repository.get_index_version(kb.active_index_version_id, workspace_id)
            if previous is not None and previous.status == IndexStatus.ACTIVE:
                previous.status = IndexStatus.READY
                self.repository.save_index_version(previous)
        index.status = IndexStatus.ACTIVE
        index.activated_at = utc_now()
        self.repository.save_index_version(index)
        kb.active_index_version_id = index.id
        kb.updated_at = utc_now()
        self.repository.save_knowledge_base(kb)
        return index

    def rollback(self, context: WorkspaceContext, kb_id: str, version_id: str) -> IndexVersion:
        require_role(context, Role.EDITOR)
        kb = self.repository.get_knowledge_base(kb_id, context.workspace_id)
        if kb is None:
            raise NotFoundError("知识库不存在")
        return self.activate(version_id, context.workspace_id)
