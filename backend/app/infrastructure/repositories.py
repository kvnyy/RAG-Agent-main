from __future__ import annotations

from collections.abc import Iterable, Sequence
from datetime import datetime, timedelta
from typing import Any

from sqlalchemy import delete, func, select
from sqlalchemy.orm import Session, sessionmaker

from ..domain.errors import ConflictError, FencingError
from ..domain.models import (
    ChatRun,
    Chunk,
    ConfigProfile,
    Document,
    DocumentStatus,
    DocumentVersion,
    IndexStatus,
    IndexVersion,
    IndexVersionSource,
    IngestionJob,
    JobStatus,
    KnowledgeBase,
    RunEvent,
    utc_now,
)
from .database import (
    AuditLogModel,
    ChatRunModel,
    ChunkModel,
    ConfigProfileModel,
    DocumentModel,
    DocumentVersionModel,
    FeedbackModel,
    IndexVersionModel,
    IndexVersionSourceModel,
    IngestionJobModel,
    JobExecutionModel,
    KnowledgeBaseModel,
    OutboxModel,
    RunEventModel,
    WorkspaceModel,
)


def _aware(value: datetime | None) -> datetime | None:
    if value is None or value.tzinfo is not None:
        return value
    return value.replace(tzinfo=utc_now().tzinfo)


class SqlAlchemyRepository:
    def __init__(self, session_factory: sessionmaker[Session]):
        self._session_factory = session_factory

    def _session(self) -> Session:
        return self._session_factory()

    def ensure_workspace(self, workspace_id: str, name: str) -> None:
        with self._session() as session:
            if session.get(WorkspaceModel, workspace_id) is None:
                session.add(WorkspaceModel(id=workspace_id, name=name))
                session.commit()

    def list_knowledge_bases(self, workspace_id: str, include_temporary: bool = True) -> list[KnowledgeBase]:
        with self._session() as session:
            stmt = select(KnowledgeBaseModel).where(
                KnowledgeBaseModel.workspace_id == workspace_id,
                KnowledgeBaseModel.deleted_at.is_(None),
            )
            if not include_temporary:
                stmt = stmt.where(KnowledgeBaseModel.is_temporary.is_(False))
            rows = session.scalars(stmt.order_by(KnowledgeBaseModel.created_at.desc())).all()
            return [self._kb(row) for row in rows]

    def get_knowledge_base(self, kb_id: str, workspace_id: str) -> KnowledgeBase | None:
        with self._session() as session:
            row = session.scalar(
                select(KnowledgeBaseModel).where(
                    KnowledgeBaseModel.id == kb_id,
                    KnowledgeBaseModel.workspace_id == workspace_id,
                    KnowledgeBaseModel.deleted_at.is_(None),
                )
            )
            return self._kb(row) if row else None

    def save_knowledge_base(self, kb: KnowledgeBase) -> None:
        with self._session() as session:
            row = session.get(KnowledgeBaseModel, kb.id)
            if row is None:
                row = KnowledgeBaseModel(id=kb.id)
                session.add(row)
            row.workspace_id = kb.workspace_id
            row.name = kb.name
            row.description = kb.description
            row.is_temporary = kb.is_temporary
            row.expires_at = kb.expires_at
            row.active_index_version_id = kb.active_index_version_id
            row.created_by = kb.created_by
            row.created_at = kb.created_at
            row.updated_at = kb.updated_at
            row.deleted_at = kb.deleted_at
            session.commit()

    def list_documents(self, kb_id: str, workspace_id: str) -> list[Document]:
        with self._session() as session:
            rows = session.scalars(
                select(DocumentModel)
                .where(
                    DocumentModel.kb_id == kb_id,
                    DocumentModel.workspace_id == workspace_id,
                    DocumentModel.deleted_at.is_(None),
                )
                .order_by(DocumentModel.created_at.desc())
            ).all()
            return [self._document(row) for row in rows]

    def get_document(self, document_id: str, workspace_id: str) -> Document | None:
        with self._session() as session:
            row = session.scalar(
                select(DocumentModel).where(
                    DocumentModel.id == document_id,
                    DocumentModel.workspace_id == workspace_id,
                    DocumentModel.deleted_at.is_(None),
                )
            )
            return self._document(row) if row else None

    def find_document_by_hash(self, kb_id: str, content_hash: str) -> Document | None:
        with self._session() as session:
            row = session.scalar(
                select(DocumentModel).where(
                    DocumentModel.kb_id == kb_id,
                    DocumentModel.content_hash == content_hash,
                    DocumentModel.deleted_at.is_(None),
                )
            )
            return self._document(row) if row else None

    def save_document(self, document: Document) -> None:
        with self._session() as session:
            row = session.get(DocumentModel, document.id)
            if row is None:
                row = DocumentModel(id=document.id)
                session.add(row)
            row.workspace_id = document.workspace_id
            row.kb_id = document.kb_id
            row.filename = document.filename
            row.mime_type = document.mime_type
            row.size_bytes = document.size_bytes
            row.content_hash = document.content_hash
            row.status = document.status.value
            row.current_version_id = document.current_version_id
            row.error = document.error
            row.metadata_json = document.metadata
            row.created_at = document.created_at
            row.updated_at = document.updated_at
            row.deleted_at = document.deleted_at
            session.commit()

    def save_document_version(self, version: DocumentVersion) -> None:
        with self._session() as session:
            row = session.get(DocumentVersionModel, version.id)
            if row is None:
                row = DocumentVersionModel(id=version.id)
                session.add(row)
            row.document_id = version.document_id
            row.version = version.version
            row.storage_key = version.storage_key
            row.parsed_key = version.parsed_key
            row.text_hash = version.text_hash
            row.canonical_key = version.canonical_key
            row.canonical_hash = version.canonical_hash
            row.canonical_schema_version = version.canonical_schema_version
            row.parser_name = version.parser_name
            row.parser_version = version.parser_version
            row.page_count = version.page_count
            row.metadata_json = version.metadata
            row.created_at = version.created_at
            session.commit()

    def get_document_version(self, version_id: str) -> DocumentVersion | None:
        with self._session() as session:
            row = session.get(DocumentVersionModel, version_id)
            if row is None:
                return None
            return DocumentVersion(
                id=row.id,
                document_id=row.document_id,
                version=row.version,
                storage_key=row.storage_key,
                parsed_key=row.parsed_key,
                text_hash=row.text_hash,
                page_count=row.page_count,
                metadata=row.metadata_json or {},
                created_at=_aware(row.created_at) or utc_now(),
                canonical_key=row.canonical_key,
                canonical_hash=row.canonical_hash,
                canonical_schema_version=row.canonical_schema_version,
                parser_name=row.parser_name,
                parser_version=row.parser_version,
            )

    def save_ingestion_bundle(
        self,
        *,
        version: DocumentVersion | None,
        document: Document | None,
        job: IngestionJob,
        event_id: str,
        payload: dict[str, Any],
    ) -> None:
        """Persist DocumentVersion/Document/IngestionJob/Outbox in one transaction."""
        with self._session() as session:
            if version is not None:
                session.add(DocumentVersionModel(
                    id=version.id, document_id=version.document_id, version=version.version,
                    storage_key=version.storage_key, parsed_key=version.parsed_key,
                    text_hash=version.text_hash, page_count=version.page_count,
                    metadata_json=version.metadata, created_at=version.created_at,
                    canonical_key=version.canonical_key, canonical_hash=version.canonical_hash,
                    canonical_schema_version=version.canonical_schema_version,
                    parser_name=version.parser_name, parser_version=version.parser_version,
                ))
            if document is not None:
                session.add(DocumentModel(
                    id=document.id, workspace_id=document.workspace_id, kb_id=document.kb_id,
                    filename=document.filename, mime_type=document.mime_type,
                    size_bytes=document.size_bytes, content_hash=document.content_hash,
                    status=document.status.value, current_version_id=document.current_version_id,
                    error=document.error, metadata_json=document.metadata,
                    created_at=document.created_at, updated_at=document.updated_at,
                    deleted_at=document.deleted_at,
                ))
            session.add(IngestionJobModel(
                id=job.id, workspace_id=job.workspace_id, kb_id=job.kb_id,
                document_id=job.document_id, status=job.status.value, progress=job.progress,
                stage=job.stage, error=job.error, created_at=job.created_at, updated_at=job.updated_at,
                document_version_id=job.document_version_id, config_snapshot=job.config_snapshot,
            ))
            session.add(OutboxModel(
                id=event_id, event_type="ingest_document", payload_json=payload,
                idempotency_key=str(payload.get("idempotency_key", event_id)),
                aggregate_id=job.id, workspace_id=job.workspace_id, trace_id=event_id,
            ))
            session.commit()

    def replace_chunks(self, version_id: str, chunks: Iterable[Chunk]) -> None:
        materialized = list(chunks)
        with self._session() as session:
            existing = session.scalars(
                select(ChunkModel).where(
                    ChunkModel.document_version_id == version_id,
                    ChunkModel.index_version_id.is_(None),
                )
            ).all()
            if existing:
                existing_ids = {row.id for row in existing}
                published_indexes = session.scalars(
                    select(IndexVersionModel).where(
                        IndexVersionModel.status.in_(["ready", "active", "superseded"])
                    )
                ).all()
                for index in published_indexes:
                    manifest = index.manifest_json or {}
                    referenced_versions = set(manifest.get("document_version_ids", []))
                    referenced_chunks = set(manifest.get("chunk_ids", []))
                    if version_id in referenced_versions or existing_ids.intersection(referenced_chunks):
                        raise ConflictError("已发布 Legacy Chunk 不可原地替换；请创建新文档版本或索引直属 Chunk")
                cited = session.scalars(select(ChatRunModel.citations_json)).all()
                if any(existing_ids.intersection({item.get("chunk_id") for item in (payload or [])}) for payload in cited):
                    raise ConflictError("已被 Citation 引用的 Legacy Chunk 不可原地替换")
            session.execute(delete(ChunkModel).where(
                ChunkModel.document_version_id == version_id,
                ChunkModel.index_version_id.is_(None),
            ))
            for chunk in materialized:
                session.add(
                    ChunkModel(
                        id=chunk.id,
                        workspace_id=chunk.workspace_id,
                        kb_id=chunk.kb_id,
                        document_id=chunk.document_id,
                        document_version_id=chunk.document_version_id,
                        ordinal=chunk.ordinal,
                        text=chunk.text,
                        page=chunk.page,
                        section=chunk.section,
                        metadata_json=chunk.metadata,
                        index_version_id=None,
                    )
                )
            session.commit()

    def list_chunks_for_versions(self, version_ids: Sequence[str]) -> list[Chunk]:
        if not version_ids:
            return []
        with self._session() as session:
            rows = session.scalars(
                select(ChunkModel)
                .where(
                    ChunkModel.document_version_id.in_(version_ids),
                    ChunkModel.index_version_id.is_(None),
                )
                .order_by(ChunkModel.document_id, ChunkModel.ordinal)
            ).all()
            return [self._chunk(row) for row in rows]

    def replace_index_chunks(self, index_version_id: str, chunks: Iterable[Chunk]) -> None:
        materialized = list(chunks)
        if any(item.index_version_id != index_version_id for item in materialized):
            raise ConflictError("Index-owned Chunk owner mismatch")
        with self._session() as session:
            index = session.get(IndexVersionModel, index_version_id)
            if index is not None and index.status in {"ready", "active", "superseded"}:
                raise ConflictError("Published index-owned Chunks are immutable")
            session.execute(delete(ChunkModel).where(ChunkModel.index_version_id == index_version_id))
            for chunk in materialized:
                session.add(ChunkModel(
                    id=chunk.id, workspace_id=chunk.workspace_id, kb_id=chunk.kb_id,
                    document_id=chunk.document_id, document_version_id=chunk.document_version_id,
                    ordinal=chunk.ordinal, text=chunk.text, page=chunk.page,
                    section=chunk.section, metadata_json=chunk.metadata,
                    index_version_id=index_version_id,
                ))
            session.commit()

    def list_index_chunks(self, index_version_id: str) -> list[Chunk]:
        with self._session() as session:
            rows = session.scalars(select(ChunkModel).where(
                ChunkModel.index_version_id == index_version_id
            ).order_by(ChunkModel.document_id, ChunkModel.ordinal)).all()
            return [self._chunk(row) for row in rows]

    def delete_index_chunks(self, index_version_id: str) -> None:
        with self._session() as session:
            index = session.get(IndexVersionModel, index_version_id)
            if index is not None and index.status in {"ready", "active", "superseded"}:
                raise ConflictError("Published index-owned Chunks cannot be deleted")
            session.execute(delete(ChunkModel).where(ChunkModel.index_version_id == index_version_id))
            session.commit()

    def list_chunks_for_scope(
        self, version_ids: Sequence[str], index_version_ids: Sequence[str],
    ) -> list[Chunk]:
        if not version_ids:
            return []
        with self._session() as session:
            rows = session.scalars(select(ChunkModel).where(
                ChunkModel.document_version_id.in_(version_ids),
                (ChunkModel.index_version_id.is_(None)) | (ChunkModel.index_version_id.in_(index_version_ids)),
            ).order_by(ChunkModel.document_id, ChunkModel.ordinal)).all()
            return [self._chunk(row) for row in rows]

    def get_chunks(self, chunk_ids: Sequence[str]) -> dict[str, Chunk]:
        if not chunk_ids:
            return {}
        with self._session() as session:
            rows = session.scalars(select(ChunkModel).where(ChunkModel.id.in_(chunk_ids))).all()
            return {row.id: self._chunk(row) for row in rows}

    def save_ingestion_job(self, job: IngestionJob) -> None:
        with self._session() as session:
            row = session.get(IngestionJobModel, job.id)
            if row is None:
                row = IngestionJobModel(id=job.id)
                session.add(row)
            row.workspace_id = job.workspace_id
            row.kb_id = job.kb_id
            row.document_id = job.document_id
            row.status = job.status.value
            row.document_version_id = job.document_version_id
            row.config_snapshot = job.config_snapshot
            row.progress = job.progress
            row.stage = job.stage
            row.error = job.error
            row.created_at = job.created_at
            row.updated_at = job.updated_at
            session.commit()

    def get_ingestion_job(self, job_id: str, workspace_id: str) -> IngestionJob | None:
        with self._session() as session:
            row = session.scalar(
                select(IngestionJobModel).where(
                    IngestionJobModel.id == job_id,
                    IngestionJobModel.workspace_id == workspace_id,
                )
            )
            if row is None:
                return None
            return IngestionJob(
                id=row.id,
                workspace_id=row.workspace_id,
                kb_id=row.kb_id,
                document_id=row.document_id,
                status=JobStatus(row.status),
                progress=row.progress,
                stage=row.stage,
                error=row.error,
                created_at=_aware(row.created_at) or utc_now(),
                updated_at=_aware(row.updated_at) or utc_now(),
                document_version_id=row.document_version_id,
                config_snapshot=row.config_snapshot or {},
            )

    def create_index_build(
        self, index: IndexVersion, sources: Iterable[IndexVersionSource], *,
        event_id: str, payload: dict[str, Any],
    ) -> None:
        """Index, frozen sources and Outbox share one transaction."""
        with self._session() as session:
            session.add(IndexVersionModel(
                id=index.id, workspace_id=index.workspace_id, kb_id=index.kb_id,
                status=index.status.value, profile_id=index.profile_id,
                profile_snapshot=index.profile_snapshot, manifest_json=index.manifest,
                created_at=index.created_at, activated_at=index.activated_at,
                error=index.error, input_hash=index.input_hash, input_source=index.input_source,
            ))
            for source in sources:
                session.add(IndexVersionSourceModel(
                    index_version_id=source.index_version_id,
                    document_version_id=source.document_version_id,
                    position=source.position, canonical_hash=source.canonical_hash,
                ))
            session.add(OutboxModel(
                id=event_id, event_type="build_index", payload_json=payload,
                idempotency_key=str(payload.get("idempotency_key", event_id)),
                aggregate_id=index.id, workspace_id=index.workspace_id, trace_id=event_id,
            ))
            session.commit()

    def save_index_version(self, index: IndexVersion) -> None:
        with self._session() as session:
            row = session.get(IndexVersionModel, index.id)
            if row is None:
                row = IndexVersionModel(id=index.id)
                session.add(row)
            row.workspace_id = index.workspace_id
            row.kb_id = index.kb_id
            row.status = index.status.value
            row.profile_id = index.profile_id
            row.profile_snapshot = index.profile_snapshot
            row.input_hash = index.input_hash
            row.input_source = index.input_source
            row.manifest_json = index.manifest
            row.created_at = index.created_at
            row.activated_at = index.activated_at
            row.error = index.error
            session.commit()

    def get_index_version(self, version_id: str, workspace_id: str) -> IndexVersion | None:
        with self._session() as session:
            row = session.scalar(
                select(IndexVersionModel).where(
                    IndexVersionModel.id == version_id,
                    IndexVersionModel.workspace_id == workspace_id,
                )
            )
            return self._index(row) if row else None

    def list_index_versions(self, kb_id: str, workspace_id: str) -> list[IndexVersion]:
        with self._session() as session:
            rows = session.scalars(
                select(IndexVersionModel)
                .where(
                    IndexVersionModel.kb_id == kb_id,
                    IndexVersionModel.workspace_id == workspace_id,
                )
                .order_by(IndexVersionModel.created_at.desc())
            ).all()
            return [self._index(row) for row in rows]

    def save_index_sources(self, sources: Iterable[IndexVersionSource]) -> None:
        with self._session() as session:
            for source in sources:
                session.add(IndexVersionSourceModel(
                    index_version_id=source.index_version_id,
                    document_version_id=source.document_version_id,
                    position=source.position,
                    canonical_hash=source.canonical_hash,
                ))
            session.commit()

    def list_index_sources(self, index_version_id: str) -> list[IndexVersionSource]:
        with self._session() as session:
            rows = session.scalars(
                select(IndexVersionSourceModel)
                .where(IndexVersionSourceModel.index_version_id == index_version_id)
                .order_by(IndexVersionSourceModel.position)
            ).all()
            return [IndexVersionSource(
                row.index_version_id, row.document_version_id, row.position, row.canonical_hash,
            ) for row in rows]

    def activate_index_version(
        self, index: IndexVersion, previous: IndexVersion | None, kb: KnowledgeBase,
        fencing_token: int | None = None,
    ) -> None:
        """Atomically switch ACTIVE/SUPERSEDED states and the KB pointer."""
        with self._session() as session:
            target = session.scalar(
                select(IndexVersionModel).where(IndexVersionModel.id == index.id).with_for_update()
            )
            knowledge_base = session.scalar(
                select(KnowledgeBaseModel).where(KnowledgeBaseModel.id == kb.id).with_for_update()
            )
            if fencing_token is not None:
                execution = session.scalar(select(JobExecutionModel).where(
                    JobExecutionModel.fencing_token == fencing_token,
                    JobExecutionModel.aggregate_id == index.id,
                    JobExecutionModel.status == "running",
                ))
                if execution is None:
                    raise FencingError("Stale index worker cannot activate this version")
            if target is None or knowledge_base is None:
                raise ConflictError("索引或知识库在激活期间已变化")
            if previous is not None and previous.id != index.id:
                old = session.get(IndexVersionModel, previous.id)
                if old is not None and old.status == IndexStatus.ACTIVE.value:
                    old.status = IndexStatus.SUPERSEDED.value
                    session.flush()
            target.status = IndexStatus.ACTIVE.value
            target.activated_at = index.activated_at
            knowledge_base.active_index_version_id = index.id
            knowledge_base.updated_at = kb.updated_at
            session.commit()

    def create_chat_run(
        self, run: ChatRun, started: RunEvent, *, event_id: str, payload: dict[str, Any],
    ) -> None:
        """Persist the run, run.started and Outbox atomically."""
        with self._session() as session:
            session.add(ChatRunModel(
                id=run.id, workspace_id=run.workspace_id, session_id=run.session_id,
                user_id=run.user_id, question=run.question, scope_json=run.scope,
                status=run.status, config_snapshot_id=run.config_snapshot_id,
                answer=run.answer, citations_json=run.citations, error=run.error,
                created_at=run.created_at, completed_at=run.completed_at,
            ))
            session.add(RunEventModel(
                id=started.id, run_id=run.id, sequence=1, event_type=started.event_type,
                data_json=started.data, created_at=started.created_at,
            ))
            session.add(OutboxModel(
                id=event_id, event_type="chat_run", payload_json=payload,
                idempotency_key=event_id, aggregate_id=run.id,
                workspace_id=run.workspace_id, trace_id=event_id,
            ))
            session.commit()

    def save_chat_run(self, run: ChatRun) -> None:
        with self._session() as session:
            row = session.get(ChatRunModel, run.id)
            if row is None:
                row = ChatRunModel(id=run.id)
                session.add(row)
            row.workspace_id = run.workspace_id
            row.session_id = run.session_id
            row.user_id = run.user_id
            row.question = run.question
            row.scope_json = run.scope
            row.status = run.status
            row.config_snapshot_id = run.config_snapshot_id
            row.answer = run.answer
            row.citations_json = run.citations
            row.error = run.error
            row.created_at = run.created_at
            row.completed_at = run.completed_at
            session.commit()

    def get_chat_run(self, run_id: str, workspace_id: str) -> ChatRun | None:
        with self._session() as session:
            row = session.scalar(
                select(ChatRunModel).where(
                    ChatRunModel.id == run_id,
                    ChatRunModel.workspace_id == workspace_id,
                )
            )
            if row is None:
                return None
            return ChatRun(
                id=row.id,
                workspace_id=row.workspace_id,
                session_id=row.session_id,
                user_id=row.user_id,
                question=row.question,
                scope=row.scope_json or {},
                status=row.status,
                config_snapshot_id=row.config_snapshot_id,
                answer=row.answer,
                citations=row.citations_json or [],
                error=row.error,
                created_at=_aware(row.created_at) or utc_now(),
                completed_at=_aware(row.completed_at),
                lease_owner=row.lease_owner,
                lease_until=_aware(row.lease_until),
                fencing_token=row.fencing_token,
            )

    def list_session_runs(
        self,
        session_id: str,
        workspace_id: str,
        limit: int = 6,
        *,
        succeeded_only: bool = True,
        user_id: str | None = None,
    ) -> list[ChatRun]:
        conditions = [
            ChatRunModel.session_id == session_id,
            ChatRunModel.workspace_id == workspace_id,
        ]
        if succeeded_only:
            conditions.append(ChatRunModel.status == "succeeded")
        if user_id is not None:
            conditions.append(ChatRunModel.user_id == user_id)
        with self._session() as session:
            rows = session.scalars(
                select(ChatRunModel)
                .where(*conditions)
                .order_by(ChatRunModel.created_at.desc())
                .limit(limit)
            ).all()
            return [
                ChatRun(
                    id=row.id,
                    workspace_id=row.workspace_id,
                    session_id=row.session_id,
                    user_id=row.user_id,
                    question=row.question,
                    scope=row.scope_json or {},
                    status=row.status,
                    config_snapshot_id=row.config_snapshot_id,
                    answer=row.answer,
                    citations=row.citations_json or [],
                    error=row.error,
                    created_at=_aware(row.created_at) or utc_now(),
                    completed_at=_aware(row.completed_at),
                )
                for row in rows
            ]

    def append_run_event(self, event: RunEvent) -> None:
        with self._session() as session:
            session.add(
                RunEventModel(
                    id=event.id,
                    run_id=event.run_id,
                    sequence=event.sequence,
                    event_type=event.event_type,
                    data_json=event.data,
                    created_at=event.created_at,
                )
            )
            session.commit()

    def list_run_events(self, run_id: str, after_sequence: int = 0) -> list[RunEvent]:
        with self._session() as session:
            rows = session.scalars(
                select(RunEventModel)
                .where(RunEventModel.run_id == run_id, RunEventModel.sequence > after_sequence)
                .order_by(RunEventModel.sequence)
            ).all()
            return [
                RunEvent(
                    id=row.id,
                    run_id=row.run_id,
                    sequence=row.sequence,
                    event_type=row.event_type,
                    data=row.data_json or {},
                    created_at=_aware(row.created_at) or utc_now(),
                )
                for row in rows
            ]

    def list_config_profiles(self, workspace_id: str, profile_type: str | None = None) -> list[ConfigProfile]:
        with self._session() as session:
            stmt = select(ConfigProfileModel).where(ConfigProfileModel.workspace_id == workspace_id)
            if profile_type:
                stmt = stmt.where(ConfigProfileModel.profile_type == profile_type)
            rows = session.scalars(
                stmt.order_by(
                    ConfigProfileModel.profile_type,
                    ConfigProfileModel.name,
                    ConfigProfileModel.version.desc(),
                )
            ).all()
            return [self._profile(row) for row in rows]

    def get_config_profile(self, profile_id: str, workspace_id: str) -> ConfigProfile | None:
        with self._session() as session:
            row = session.scalar(
                select(ConfigProfileModel).where(
                    ConfigProfileModel.id == profile_id,
                    ConfigProfileModel.workspace_id == workspace_id,
                )
            )
            return self._profile(row) if row else None

    def get_active_profile(self, workspace_id: str, profile_type: str, name: str) -> ConfigProfile | None:
        with self._session() as session:
            row = session.scalar(
                select(ConfigProfileModel)
                .where(
                    ConfigProfileModel.workspace_id == workspace_id,
                    ConfigProfileModel.profile_type == profile_type,
                    ConfigProfileModel.name == name,
                    ConfigProfileModel.is_active.is_(True),
                )
                .order_by(ConfigProfileModel.version.desc())
            )
            return self._profile(row) if row else None

    def get_first_active_profile(self, workspace_id: str, profile_type: str) -> ConfigProfile | None:
        with self._session() as session:
            row = session.scalar(
                select(ConfigProfileModel)
                .where(
                    ConfigProfileModel.workspace_id == workspace_id,
                    ConfigProfileModel.profile_type == profile_type,
                    ConfigProfileModel.is_active.is_(True),
                )
                .order_by(ConfigProfileModel.created_at.desc())
            )
            return self._profile(row) if row else None

    def save_config_profile(self, profile: ConfigProfile) -> None:
        with self._session() as session:
            row = session.get(ConfigProfileModel, profile.id)
            if row is None:
                row = ConfigProfileModel(id=profile.id)
                session.add(row)
            row.workspace_id = profile.workspace_id
            row.profile_type = profile.profile_type
            row.name = profile.name
            row.version = profile.version
            row.status = profile.status
            row.config_json = profile.config
            row.is_active = profile.is_active
            row.secret_values = profile.secret_values
            row.created_at = profile.created_at
            session.commit()

    def activate_config_profile(self, profile: ConfigProfile) -> None:
        with self._session() as session:
            rows = session.scalars(
                select(ConfigProfileModel).where(
                    ConfigProfileModel.workspace_id == profile.workspace_id,
                    ConfigProfileModel.profile_type == profile.profile_type,
                )
            ).all()
            for row in rows:
                row.is_active = row.id == profile.id
            session.commit()

    def delete_config_profile(self, profile_id: str, workspace_id: str) -> None:
        with self._session() as session:
            row = session.scalar(
                select(ConfigProfileModel).where(
                    ConfigProfileModel.id == profile_id,
                    ConfigProfileModel.workspace_id == workspace_id,
                )
            )
            if row is not None:
                session.delete(row)
                session.commit()

    def normalize_active_config_profiles(self, workspace_id: str) -> None:
        with self._session() as session:
            rows = session.scalars(
                select(ConfigProfileModel)
                .where(
                    ConfigProfileModel.workspace_id == workspace_id,
                )
                .order_by(
                    ConfigProfileModel.profile_type,
                    ConfigProfileModel.created_at.desc(),
                )
            ).all()
            grouped: dict[str, list[ConfigProfileModel]] = {}
            for row in rows:
                grouped.setdefault(row.profile_type, []).append(row)
            changed = False
            for group in grouped.values():
                active = [row for row in group if row.is_active]
                keeper = active[0] if active else group[0]
                for row in group:
                    expected = row.id == keeper.id
                    if row.is_active != expected:
                        row.is_active = expected
                        changed = True
            if changed:
                session.commit()

    @staticmethod
    def _outbox_dict(row) -> dict[str, Any]:
        return {
            "id": row.id, "event_type": row.event_type, "payload": row.payload_json or {},
            "schema_version": row.schema_version, "idempotency_key": row.idempotency_key,
            "aggregate_id": row.aggregate_id, "workspace_id": row.workspace_id,
            "trace_id": row.trace_id, "status": row.status, "attempts": row.attempts,
            "max_attempts": row.max_attempts, "fencing_token": row.fencing_token,
            "lease_owner": row.lease_owner, "lease_until": _aware(row.lease_until),
            "next_attempt_at": _aware(row.next_attempt_at), "error": row.error,
            "error_code": row.error_code, "created_at": _aware(row.created_at),
            "processed_at": _aware(row.processed_at),
        }

    def append_outbox(
        self, event_id: str, event_type: str, payload: dict[str, Any], *,
        max_attempts: int = 5, schema_version: str = "1.0", idempotency_key: str = "",
        trace_id: str = "",
    ) -> None:
        aggregate_id = str(payload.get("job_id") or payload.get("index_id") or payload.get("run_id") or "")
        with self._session() as session:
            if session.get(OutboxModel, event_id) is not None:
                return
            session.add(OutboxModel(
                id=event_id, event_type=event_type, payload_json=payload,
                schema_version=schema_version, idempotency_key=idempotency_key or event_id,
                aggregate_id=aggregate_id, workspace_id=str(payload.get("workspace_id", "")),
                trace_id=trace_id or event_id, max_attempts=max_attempts,
            ))
            session.commit()

    def get_outbox(self, event_id: str) -> dict[str, Any] | None:
        with self._session() as session:
            row = session.get(OutboxModel, event_id)
            return self._outbox_dict(row) if row is not None else None

    def list_pending_outbox(self, limit: int = 100, force: bool = False) -> list[dict[str, Any]]:
        now = utc_now()
        with self._session() as session:
            rows = session.scalars(
                select(OutboxModel).order_by(OutboxModel.created_at).limit(limit)
            ).all()
            result = []
            for row in rows:
                if row.status in {"published", "failed"} or row.processed_at is not None:
                    continue
                if not force and row.next_attempt_at is not None and _aware(row.next_attempt_at) > now:
                    continue
                if row.status == "publishing" and row.lease_until is not None and _aware(row.lease_until) > now and not force:
                    continue
                result.append(self._outbox_dict(row))
            return result

    def claim_outbox(
        self, event_id: str, worker_id: str, *, lease_seconds: int = 60, force: bool = False,
    ) -> dict[str, Any] | None:
        now = utc_now()
        with self._session() as session:
            row = session.scalar(select(OutboxModel).where(OutboxModel.id == event_id).with_for_update())
            if row is None or row.status in {"published", "failed"} or row.processed_at is not None:
                return None
            if not force and row.next_attempt_at is not None and _aware(row.next_attempt_at) > now:
                return None
            if row.status == "publishing" and row.lease_until is not None and _aware(row.lease_until) > now and not force:
                return None
            row.status = "publishing"
            row.lease_owner = worker_id
            row.lease_until = now + timedelta(seconds=lease_seconds)
            row.fencing_token += 1
            row.error = ""
            row.error_code = ""
            session.commit()
            return self._outbox_dict(row)

    def mark_outbox_published(self, event_id: str, fencing_token: int) -> bool:
        with self._session() as session:
            row = session.scalar(select(OutboxModel).where(OutboxModel.id == event_id).with_for_update())
            if row is None or row.status == "published":
                return False
            if row.fencing_token != fencing_token or row.status != "publishing":
                return False
            row.status = "published"
            row.processed_at = utc_now()
            row.lease_until = None
            row.lease_owner = ""
            session.commit()
            return True

    def schedule_outbox_retry(
        self, event_id: str, fencing_token: int, error: str, *, permanent: bool = False,
    ) -> str:
        with self._session() as session:
            row = session.scalar(select(OutboxModel).where(OutboxModel.id == event_id).with_for_update())
            if row is None or row.fencing_token != fencing_token or row.status != "publishing":
                return "fenced"
            row.attempts += 1
            row.error = error[:4000]
            terminal = permanent or row.attempts >= row.max_attempts
            row.status = "failed" if terminal else "retry_scheduled"
            row.error_code = "permanent_dispatch_error" if permanent else (
                "max_attempts_exceeded" if terminal else "temporary_dispatch_error"
            )
            row.next_attempt_at = None if terminal else utc_now() + timedelta(seconds=min(60, 2 ** row.attempts))
            row.lease_until = None
            row.lease_owner = ""
            session.commit()
            return row.status

    def mark_outbox_done(self, event_id: str, error: str = "") -> None:
        """Legacy acknowledgement API; new relays use fenced conditional methods."""
        with self._session() as session:
            row = session.get(OutboxModel, event_id)
            if row is None:
                return
            row.error = error[:4000]
            if not error:
                row.status = "published"
                row.processed_at = utc_now()
                row.lease_until = None
            else:
                row.attempts += 1
                row.status = "failed" if row.attempts >= row.max_attempts else "retry_scheduled"
                row.error_code = "legacy_dispatch_error"
                row.next_attempt_at = utc_now()
            session.commit()

    @staticmethod
    def _job_dict(row) -> dict[str, Any]:
        return {
            "event_id": row.event_id, "event_type": row.event_type,
            "aggregate_id": row.aggregate_id, "workspace_id": row.workspace_id,
            "status": row.status, "attempt": row.attempt, "max_attempts": row.max_attempts,
            "fencing_token": row.fencing_token, "lease_owner": row.lease_owner,
            "lease_until": _aware(row.lease_until), "heartbeat_at": _aware(row.heartbeat_at),
            "trace_id": row.trace_id, "error_code": row.error_code, "error": row.error,
        }

    def get_job_execution(self, event_id: str) -> dict[str, Any] | None:
        with self._session() as session:
            row = session.get(JobExecutionModel, event_id)
            return self._job_dict(row) if row is not None else None

    def lease_job(
        self, event_id: str, event_type: str, aggregate_id: str, workspace_id: str,
        worker_id: str, *, lease_seconds: int = 60, trace_id: str = "",
    ) -> dict[str, Any] | None:
        now = utc_now()
        with self._session() as session:
            row = session.scalar(select(JobExecutionModel).where(JobExecutionModel.event_id == event_id).with_for_update())
            if row is None:
                row = JobExecutionModel(
                    event_id=event_id, event_type=event_type, aggregate_id=aggregate_id,
                    workspace_id=workspace_id, idempotency_key=event_id, status="running",
                    lease_owner=worker_id, lease_until=now + timedelta(seconds=lease_seconds),
                    heartbeat_at=now, trace_id=trace_id or event_id,
                )
                session.add(row)
            else:
                if row.status in {"succeeded", "failed", "cancelled"}:
                    return None
                if row.status == "running" and row.lease_until is not None and _aware(row.lease_until) > now:
                    return None
                row.attempt += 1
                row.fencing_token += 1
                row.status = "running"
                row.lease_owner = worker_id
                row.lease_until = now + timedelta(seconds=lease_seconds)
                row.heartbeat_at = now
                row.error = ""
                row.error_code = ""
            if event_type == "chat_run":
                chat = session.get(ChatRunModel, aggregate_id)
                if chat is not None and chat.status not in {"succeeded", "failed", "cancelled"}:
                    chat.lease_owner = worker_id
                    chat.lease_until = row.lease_until
                    chat.fencing_token = row.fencing_token
            session.commit()
            return self._job_dict(row)

    def heartbeat_job(self, event_id: str, fencing_token: int, *, lease_seconds: int = 60) -> bool:
        with self._session() as session:
            row = session.get(JobExecutionModel, event_id)
            if row is None or row.fencing_token != fencing_token or row.status != "running":
                return False
            now = utc_now()
            row.heartbeat_at = now
            row.lease_until = now + timedelta(seconds=lease_seconds)
            row.updated_at = now
            if row.event_type == "chat_run":
                chat = session.get(ChatRunModel, row.aggregate_id)
                if chat is not None and chat.fencing_token == fencing_token:
                    chat.lease_until = row.lease_until
            session.commit()
            return True

    def complete_job(self, event_id: str, fencing_token: int) -> None:
        with self._session() as session:
            row = session.get(JobExecutionModel, event_id)
            if row is None or row.fencing_token != fencing_token or row.status != "running":
                raise FencingError("Stale or unknown JobExecution")
            row.status = "succeeded"
            row.completed_at = utc_now()
            row.updated_at = row.completed_at
            row.lease_until = None
            session.commit()

    def fail_job(
        self, event_id: str, fencing_token: int, error: str, *, permanent: bool = False,
    ) -> str:
        with self._session() as session:
            row = session.get(JobExecutionModel, event_id)
            if row is None or row.fencing_token != fencing_token:
                raise FencingError("Stale or unknown JobExecution")
            terminal = permanent or row.attempt >= row.max_attempts
            row.status = "failed" if terminal else "retry_scheduled"
            row.error = error[:4000]
            row.error_code = "permanent_job_error" if permanent else (
                "max_attempts_exceeded" if terminal else "temporary_job_error"
            )
            row.lease_until = None
            row.updated_at = utc_now()
            row.completed_at = row.updated_at if terminal else None
            session.commit()
            return row.status

    def assert_fencing_token(self, fencing_token: int, aggregate_id: str) -> None:
        with self._session() as session:
            row = session.scalar(select(JobExecutionModel).where(
                JobExecutionModel.fencing_token == fencing_token,
                JobExecutionModel.aggregate_id == aggregate_id,
                JobExecutionModel.status == "running",
            ))
            if row is None:
                raise FencingError("Stale worker side effect rejected")

    def complete_chat_run(
        self, run: ChatRun, events: Iterable[RunEvent], *, fencing_token: int | None = None,
    ) -> bool:
        run.validate_terminal()
        with self._session() as session:
            row = session.scalar(select(ChatRunModel).where(ChatRunModel.id == run.id).with_for_update())
            if row is None:
                raise ConflictError("ChatRun disappeared during completion")
            if row.status in {"succeeded", "failed", "cancelled"}:
                return False
            if fencing_token is not None:
                execution = session.scalar(select(JobExecutionModel).where(
                    JobExecutionModel.fencing_token == fencing_token,
                    JobExecutionModel.aggregate_id == run.id,
                    JobExecutionModel.status == "running",
                ))
                if execution is None or row.fencing_token != fencing_token:
                    raise FencingError("Stale chat worker cannot commit completion")
            row.status = run.status
            row.answer = run.answer
            row.citations_json = run.citations
            row.error = run.error
            row.completed_at = run.completed_at
            row.lease_until = None
            sequence = int(session.scalar(
                select(func.max(RunEventModel.sequence)).where(RunEventModel.run_id == run.id)
            ) or 0)
            for event in events:
                sequence += 1
                session.add(RunEventModel(
                    id=event.id, run_id=run.id, sequence=sequence,
                    event_type=event.event_type, data_json=event.data, created_at=event.created_at,
                ))
            session.commit()
            return True

    def list_orphan_index_artifacts(self, older_than: datetime) -> list[str]:
        """Only failed, unpublished and unreferenced namespaces are reclaimable."""
        with self._session() as session:
            active_ids = set(session.scalars(select(KnowledgeBaseModel.active_index_version_id)).all())
            running_ids = set(session.scalars(select(JobExecutionModel.aggregate_id).where(
                JobExecutionModel.status.in_(["running", "leased", "retry_scheduled"])
            )).all())
            rows = session.scalars(select(IndexVersionModel).where(
                IndexVersionModel.status == IndexStatus.FAILED.value,
                IndexVersionModel.created_at < older_than,
            )).all()
            return [row.id for row in rows if row.id not in active_ids and row.id not in running_ids]

    def list_orphan_object_keys(self, older_than: datetime) -> list[str]:
        """Exclude current versions and every frozen/manifest index reference."""
        with self._session() as session:
            protected = set(session.scalars(select(DocumentModel.current_version_id)).all())
            protected.update(session.scalars(select(IndexVersionSourceModel.document_version_id)).all())
            manifests = session.scalars(select(IndexVersionModel.manifest_json)).all()
            for manifest in manifests:
                protected.update((manifest or {}).get("document_version_ids", []))
            all_versions = session.scalars(select(DocumentVersionModel)).all()
            versions = [row for row in all_versions if _aware(row.created_at) < older_than]
            protected_storage = {
                row.storage_key for row in all_versions
                if row.id in protected or _aware(row.created_at) >= older_than
            }
            keys = []
            for row in versions:
                if row.id in protected:
                    continue
                keys.extend(key for key in (row.parsed_key, row.canonical_key) if key)
                if row.storage_key and row.storage_key not in protected_storage:
                    keys.append(row.storage_key)
            return list(dict.fromkeys(keys))

    def add_feedback(self, workspace_id: str, user_id: str, payload: dict[str, Any]) -> str:
        import uuid

        feedback_id = uuid.uuid4().hex
        with self._session() as session:
            session.add(
                FeedbackModel(
                    id=feedback_id,
                    workspace_id=workspace_id,
                    user_id=user_id,
                    payload_json=payload,
                )
            )
            session.commit()
        return feedback_id

    def add_audit(
        self,
        workspace_id: str,
        user_id: str,
        action: str,
        resource: str,
        result: str,
        details: dict[str, Any],
    ) -> None:
        import uuid

        with self._session() as session:
            session.add(
                AuditLogModel(
                    id=uuid.uuid4().hex,
                    workspace_id=workspace_id,
                    user_id=user_id,
                    action=action,
                    resource=resource,
                    result=result,
                    details_json=details,
                )
            )
            session.commit()

    def list_expired_temporary_kbs(self, now: datetime) -> list[KnowledgeBase]:
        with self._session() as session:
            rows = session.scalars(
                select(KnowledgeBaseModel).where(
                    KnowledgeBaseModel.is_temporary.is_(True),
                    KnowledgeBaseModel.deleted_at.is_(None),
                    KnowledgeBaseModel.expires_at.is_not(None),
                    KnowledgeBaseModel.expires_at < now,
                )
            ).all()
            return [self._kb(row) for row in rows]

    def soft_delete_knowledge_base(self, kb_id: str, workspace_id: str) -> None:
        with self._session() as session:
            row = session.scalar(
                select(KnowledgeBaseModel).where(
                    KnowledgeBaseModel.id == kb_id,
                    KnowledgeBaseModel.workspace_id == workspace_id,
                )
            )
            if row is not None:
                row.deleted_at = utc_now()
                session.commit()

    @staticmethod
    def _kb(row: KnowledgeBaseModel) -> KnowledgeBase:
        return KnowledgeBase(
            id=row.id,
            workspace_id=row.workspace_id,
            name=row.name,
            description=row.description,
            is_temporary=row.is_temporary,
            expires_at=_aware(row.expires_at),
            active_index_version_id=row.active_index_version_id,
            created_by=row.created_by,
            created_at=_aware(row.created_at) or utc_now(),
            updated_at=_aware(row.updated_at) or utc_now(),
            deleted_at=_aware(row.deleted_at),
        )

    @staticmethod
    def _document(row: DocumentModel) -> Document:
        return Document(
            id=row.id,
            workspace_id=row.workspace_id,
            kb_id=row.kb_id,
            filename=row.filename,
            mime_type=row.mime_type,
            size_bytes=row.size_bytes,
            content_hash=row.content_hash,
            status=DocumentStatus(row.status),
            current_version_id=row.current_version_id,
            error=row.error,
            metadata=row.metadata_json or {},
            created_at=_aware(row.created_at) or utc_now(),
            updated_at=_aware(row.updated_at) or utc_now(),
            deleted_at=_aware(row.deleted_at),
        )

    @staticmethod
    def _chunk(row: ChunkModel) -> Chunk:
        return Chunk(
            id=row.id,
            workspace_id=row.workspace_id,
            kb_id=row.kb_id,
            document_id=row.document_id,
            document_version_id=row.document_version_id,
            ordinal=row.ordinal,
            text=row.text,
            page=row.page,
            section=row.section,
            metadata=row.metadata_json or {},
            index_version_id=row.index_version_id,
        )

    @staticmethod
    def _index(row: IndexVersionModel) -> IndexVersion:
        return IndexVersion(
            id=row.id,
            workspace_id=row.workspace_id,
            kb_id=row.kb_id,
            status=IndexStatus(row.status),
            profile_id=row.profile_id,
            profile_snapshot=row.profile_snapshot or {},
            manifest=row.manifest_json or {},
            created_at=_aware(row.created_at) or utc_now(),
            activated_at=_aware(row.activated_at),
            error=row.error,
            input_hash=row.input_hash,
            input_source=row.input_source,
        )

    @staticmethod
    def _profile(row: ConfigProfileModel) -> ConfigProfile:
        return ConfigProfile(
            id=row.id,
            workspace_id=row.workspace_id,
            profile_type=row.profile_type,
            name=row.name,
            version=row.version,
            status=row.status,
            config=row.config_json or {},
            is_active=row.is_active,
            secret_values=row.secret_values or {},
            created_at=_aware(row.created_at) or utc_now(),
        )

class RepositoryDocumentReadStore:
    """RAG-specific read adapter; authorization remains resolved by Application."""

    def __init__(self, repository: SqlAlchemyRepository):
        self.repository = repository

    def _record(self, chunk: Chunk) -> dict[str, Any]:
        document = self.repository.get_document(chunk.document_id, chunk.workspace_id)
        return {
            "document_name": document.filename if document else "",
            "chunk_id": chunk.id, "workspace_id": chunk.workspace_id, "kb_id": chunk.kb_id,
            "document_id": chunk.document_id, "document_version_id": chunk.document_version_id,
            "index_version_id": getattr(chunk, "index_version_id", None),
            "ordinal": chunk.ordinal, "text": chunk.text, "page": chunk.page,
            "section": chunk.section, "metadata": dict(chunk.metadata or {}),
        }

    def _allowed(self, chunk: Chunk, scope) -> bool:
        if chunk.workspace_id != scope.workspace_id or chunk.document_version_id not in scope.document_version_ids:
            return False
        if scope.knowledge_base_ids and chunk.kb_id not in scope.knowledge_base_ids:
            return False
        if scope.document_ids and chunk.document_id not in scope.document_ids:
            return False
        owner = getattr(chunk, "index_version_id", None)
        return owner is None or owner in scope.index_version_ids

    def get_chunks(self, chunk_ids, scope):
        return [self._record(chunk) for chunk in self.repository.get_chunks(chunk_ids).values() if self._allowed(chunk, scope)]

    def list_chunks(self, scope):
        chunks = self.repository.list_chunks_for_scope(
            scope.document_version_ids, scope.index_version_ids,
        )
        return [self._record(chunk) for chunk in chunks if self._allowed(chunk, scope)]
