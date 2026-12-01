from __future__ import annotations

from collections.abc import Iterable, Sequence
from datetime import datetime
from typing import Any

from sqlalchemy import delete, select
from sqlalchemy.orm import Session, sessionmaker

from ..domain.models import (
    ChatRun,
    Chunk,
    ConfigProfile,
    Document,
    DocumentStatus,
    DocumentVersion,
    IndexStatus,
    IndexVersion,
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
    IngestionJobModel,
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
            )

    def replace_chunks(self, version_id: str, chunks: Iterable[Chunk]) -> None:
        with self._session() as session:
            session.execute(delete(ChunkModel).where(ChunkModel.document_version_id == version_id))
            for chunk in chunks:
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
                    )
                )
            session.commit()

    def list_chunks_for_versions(self, version_ids: Sequence[str]) -> list[Chunk]:
        if not version_ids:
            return []
        with self._session() as session:
            rows = session.scalars(
                select(ChunkModel)
                .where(ChunkModel.document_version_id.in_(version_ids))
                .order_by(ChunkModel.document_id, ChunkModel.ordinal)
            ).all()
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
            )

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

    def append_outbox(self, event_id: str, event_type: str, payload: dict[str, Any]) -> None:
        with self._session() as session:
            session.add(
                OutboxModel(
                    id=event_id,
                    event_type=event_type,
                    payload_json=payload,
                )
            )
            session.commit()

    def list_pending_outbox(self, limit: int = 100) -> list[dict[str, Any]]:
        with self._session() as session:
            rows = session.scalars(
                select(OutboxModel)
                .where(OutboxModel.processed_at.is_(None))
                .order_by(OutboxModel.created_at)
                .limit(limit)
            ).all()
            return [
                {
                    "id": row.id,
                    "event_type": row.event_type,
                    "payload": row.payload_json or {},
                    "created_at": _aware(row.created_at),
                }
                for row in rows
            ]

    def mark_outbox_done(self, event_id: str, error: str = "") -> None:
        with self._session() as session:
            row = session.get(OutboxModel, event_id)
            if row is not None:
                row.error = error
                if not error:
                    row.processed_at = utc_now()
                session.commit()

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
