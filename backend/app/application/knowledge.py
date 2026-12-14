from __future__ import annotations

import json
from dataclasses import asdict
from pathlib import Path

from ..domain.documents import SUPPORTED_EXTENSIONS, detect_mime
from ..domain.errors import ConflictError, FencingError, NotFoundError, ValidationError
from ..domain.models import (
    Chunk,
    Document,
    DocumentStatus,
    DocumentVersion,
    IngestionJob,
    JobStatus,
    KnowledgeBase,
    Role,
    WorkspaceContext,
    utc_now,
)
from ..domain.ports import JobDispatcherPort, ObjectStoragePort, RepositoryPort
from ..rag.contracts.base import ContractError, stable_hash
from ..rag.contracts.documents import SourceReference
from .common import EventWriter, new_id, require_role, sha256_bytes, temporary_expiry


class KnowledgeService:
    def __init__(
        self,
        repository: RepositoryPort,
        storage: ObjectStoragePort,
        dispatcher: JobDispatcherPort,
        max_upload_bytes: int,
        temp_kb_ttl_hours: int,
    ):
        self.repository = repository
        self.storage = storage
        self.dispatcher = dispatcher
        self.max_upload_bytes = max_upload_bytes
        self.temp_kb_ttl_hours = temp_kb_ttl_hours

    def create(
        self,
        context: WorkspaceContext,
        name: str,
        description: str = "",
        temporary: bool = False,
    ) -> KnowledgeBase:
        require_role(context, Role.EDITOR)
        if not name.strip():
            raise ValidationError("知识库名称不能为空")
        knowledge_base = KnowledgeBase(
            id=new_id("kb"),
            workspace_id=context.workspace_id,
            name=name.strip(),
            description=description.strip(),
            is_temporary=temporary,
            expires_at=temporary_expiry(self.temp_kb_ttl_hours) if temporary else None,
            created_by=context.user_id,
        )
        self.repository.save_knowledge_base(knowledge_base)
        return knowledge_base

    def list(self, context: WorkspaceContext, include_temporary: bool = True) -> list[KnowledgeBase]:
        return self.repository.list_knowledge_bases(context.workspace_id, include_temporary)

    def get(self, context: WorkspaceContext, kb_id: str) -> KnowledgeBase:
        kb = self.repository.get_knowledge_base(kb_id, context.workspace_id)
        if kb is None:
            raise NotFoundError("知识库不存在")
        return kb

    def delete(self, context: WorkspaceContext, kb_id: str) -> None:
        require_role(context, Role.WORKSPACE_ADMIN)
        self.get(context, kb_id)
        self.repository.soft_delete_knowledge_base(kb_id, context.workspace_id)

    def list_documents(self, context: WorkspaceContext, kb_id: str) -> list[Document]:
        self.get(context, kb_id)
        return self.repository.list_documents(kb_id, context.workspace_id)

    def upload(
        self,
        context: WorkspaceContext,
        kb_id: str,
        filename: str,
        data: bytes,
        mime_type: str | None = None,
    ) -> tuple[Document, IngestionJob | None, bool]:
        require_role(context, Role.EDITOR)
        kb = self.get(context, kb_id)
        safe_name = Path(filename).name
        suffix = Path(safe_name).suffix.lower()
        if suffix not in SUPPORTED_EXTENSIONS:
            raise ValidationError(f"不支持的文件格式: {suffix or 'unknown'}")
        if len(data) > self.max_upload_bytes:
            raise ValidationError("文件超过上传大小限制")
        if not data:
            raise ValidationError("文件内容为空")
        content_hash = sha256_bytes(data)
        existing = self.repository.find_document_by_hash(kb_id, content_hash)
        if existing is not None:
            if existing.status != DocumentStatus.FAILED:
                return existing, None, True
            if not existing.current_version_id:
                raise ValidationError("失败文档缺少原始版本，无法自动重试")
            existing.status = DocumentStatus.UPLOADED
            existing.error = ""
            existing.updated_at = utc_now()
            self.repository.save_document(existing)
            return existing, self._queue_ingestion(context, kb_id, existing), False

        document_id = new_id("doc")
        version_id = new_id("ver")
        storage_key = f"{context.workspace_id}/{kb.id}/{document_id}/{version_id}/original/{safe_name}"
        self.storage.put(storage_key, data, detect_mime(safe_name, mime_type))
        version = DocumentVersion(
            id=version_id,
            document_id=document_id,
            version=1,
            storage_key=storage_key,
            metadata={"original_filename": safe_name},
        )
        document = Document(
            id=document_id,
            workspace_id=context.workspace_id,
            kb_id=kb_id,
            filename=safe_name,
            mime_type=detect_mime(safe_name, mime_type),
            size_bytes=len(data),
            content_hash=content_hash,
            status=DocumentStatus.UPLOADED,
            current_version_id=version_id,
        )
        job = self._queue_ingestion(context, kb_id, document, version=version)
        return document, job, False

    def _queue_ingestion(
        self,
        context: WorkspaceContext,
        kb_id: str,
        document: Document,
        version: DocumentVersion | None = None,
    ) -> IngestionJob:
        parser_snapshot = {"name": ""}
        metadata_snapshot = {"allow_fallback": False}
        idempotency_key = stable_hash({
            "document_version_id": document.current_version_id or "",
            "parser": parser_snapshot, "metadata": metadata_snapshot,
        })
        job = IngestionJob(
            id=new_id("job"),
            workspace_id=context.workspace_id,
            kb_id=kb_id,
            document_id=document.id,
            document_version_id=document.current_version_id or "",
            config_snapshot={
                "schema_version": "1.0",
                "parser": parser_snapshot,
                "metadata": metadata_snapshot,
                "idempotency_key": idempotency_key,
            },
        )
        payload = {
            "job_id": job.id, "workspace_id": context.workspace_id,
            "idempotency_key": idempotency_key,
        }
        event_id = new_id("out")
        self.repository.save_ingestion_bundle(
            version=version,
            document=document if version is not None else None,
            job=job,
            event_id=event_id,
            payload=payload,
        )
        self.dispatcher.submit(event_id, "ingest_document", payload)
        self.repository.mark_outbox_done(event_id)
        return job

    def delete_document(self, context: WorkspaceContext, kb_id: str, document_id: str) -> None:
        require_role(context, Role.WORKSPACE_ADMIN)
        self.get(context, kb_id)
        document = self.repository.get_document(document_id, context.workspace_id)
        if document is None or document.kb_id != kb_id:
            raise NotFoundError("文档不存在")
        document.status = DocumentStatus.DELETED
        document.deleted_at = utc_now()
        document.updated_at = utc_now()
        self.repository.save_document(document)

    def promote_temporary(
        self,
        context: WorkspaceContext,
        temporary_kb_id: str,
        target_name: str,
    ) -> KnowledgeBase:
        source = self.get(context, temporary_kb_id)
        if not source.is_temporary:
            return source
        target = self.create(context, target_name, "由临时附件沉淀")
        for document in self.repository.list_documents(temporary_kb_id, context.workspace_id):
            new_document_id = new_id("doc")
            source_version = (
                self.repository.get_document_version(document.current_version_id)
                if document.current_version_id
                else None
            )
            target_version_id = new_id("ver") if source_version else None
            if source_version and target_version_id:
                self.repository.save_document_version(
                    DocumentVersion(
                        id=target_version_id,
                        document_id=new_document_id,
                        version=1,
                        storage_key=source_version.storage_key,
                        parsed_key=source_version.parsed_key,
                        text_hash=source_version.text_hash,
                        page_count=source_version.page_count,
                        metadata=source_version.metadata,
                    )
                )
            new_document = Document(
                id=new_document_id,
                workspace_id=context.workspace_id,
                kb_id=target.id,
                filename=document.filename,
                mime_type=document.mime_type,
                size_bytes=document.size_bytes,
                content_hash=document.content_hash,
                status=document.status,
                current_version_id=target_version_id,
                metadata=document.metadata,
            )
            self.repository.save_document(new_document)
            if document.current_version_id:
                chunks = self.repository.list_chunks_for_versions([document.current_version_id])
                copied = [
                    Chunk(
                        id=new_id("chk"),
                        workspace_id=context.workspace_id,
                        kb_id=target.id,
                        document_id=new_document.id,
                        document_version_id=target_version_id or chunk.document_version_id,
                        ordinal=chunk.ordinal,
                        text=chunk.text,
                        page=chunk.page,
                        section=chunk.section,
                        metadata=chunk.metadata,
                    )
                    for chunk in chunks
                ]
                if target_version_id:
                    self.repository.replace_chunks(target_version_id, copied)
        return target


class IngestionService:
    def __init__(
        self,
        repository: RepositoryPort,
        storage: ObjectStoragePort,
        parser,
        chunker,
        events: EventWriter,
        ingestion_pipeline=None,
    ):
        self.repository = repository
        self.storage = storage
        self.parser = parser
        self.chunker = chunker
        self.events = events
        self.ingestion_pipeline = ingestion_pipeline

    def run(self, job_id: str, workspace_id: str, fencing_token: int | None = None) -> None:
        job = self.repository.get_ingestion_job(job_id, workspace_id)
        if job is None:
            raise NotFoundError("解析任务不存在")
        if job.status == JobStatus.SUCCEEDED:
            return
        document = self.repository.get_document(job.document_id, job.workspace_id)
        if document is None or not document.current_version_id:
            raise NotFoundError("文档不存在")
        version_id = job.document_version_id or document.current_version_id
        version = self.repository.get_document_version(version_id)
        if version is None:
            raise NotFoundError("文档版本不存在")
        if document.current_version_id != version.id:
            raise ConflictError("Ingestion job no longer targets the document current version")
        try:
            self._set_job(job, JobStatus.RUNNING, 10, "parsing")
            self.events.emit(job.id, "stage.started", {"stage": "parsing", "progress": 10})
            document.status = DocumentStatus.PARSING
            document.updated_at = utc_now()
            self.repository.save_document(document)
            if self.ingestion_pipeline is not None:
                try:
                    ingestion = self.ingestion_pipeline.run(
                        SourceReference(
                            uri=f"object://{version.storage_key}",
                            storage_key=version.storage_key,
                            metadata={"filename": document.filename, "mime_type": document.mime_type},
                        ),
                        version.id,
                        parser_name=str(job.config_snapshot.get("parser", {}).get("name", "")),
                        metadata_config=job.config_snapshot.get("metadata", {}),
                    )
                except ContractError as exc:
                    raise ValidationError(str(exc)) from exc
                parsed_text = ingestion.canonical.text
                parsed_metadata = dict(ingestion.metadata)
            else:
                data = self.storage.get(version.storage_key)
                parsed = self.parser.parse(document.filename, data)
                if not parsed.text.strip():
                    raise ValidationError("文档解析结果为空")
                parsed_text = parsed.text
                parsed_metadata = dict(parsed.metadata)
                ingestion = None
            base_key = version.storage_key.rsplit("/original/", 1)[0]
            parsed_key = base_key + "/parsed/content.txt"
            self.storage.put(parsed_key, parsed_text.encode("utf-8"), "text/plain; charset=utf-8")
            version.parsed_key = parsed_key
            version.text_hash = sha256_bytes(parsed_text.encode("utf-8"))
            version.page_count = int(parsed_metadata.get("page_count", 0))
            version.metadata = {**(version.metadata or {}), **parsed_metadata}
            if ingestion is not None:
                canonical_key = base_key + "/canonical/document.json"
                canonical_payload = json.dumps(asdict(ingestion.canonical), ensure_ascii=False).encode("utf-8")
                self.storage.put(canonical_key, canonical_payload, "application/json; charset=utf-8")
                version.canonical_key = canonical_key
                version.canonical_hash = ingestion.canonical.canonical_hash
                version.canonical_schema_version = ingestion.canonical.schema_version
                version.parser_name = ingestion.canonical.parser_name
                version.parser_version = ingestion.canonical.parser_version
                if not version.page_count:
                    version.page_count = max((block.page or 0 for block in ingestion.canonical.blocks), default=0)
            self.repository.save_document_version(version)

            self._set_job(job, JobStatus.RUNNING, 55, "chunking")
            self.events.emit(job.id, "stage.started", {"stage": "chunking", "progress": 55})
            document.status = DocumentStatus.CHUNKING
            self.repository.save_document(document)
            index_profile = self.repository.get_first_active_profile(job.workspace_id, "index")
            profile_config = index_profile.config if index_profile else {}
            chunk_size = int(profile_config.get("chunk_size", 800))
            chunk_overlap = int(profile_config.get("chunk_overlap", 100))
            chunks_text = self.chunker(
                parsed_text,
                max_chars=max(100, chunk_size),
                overlap=max(0, min(chunk_overlap, chunk_size // 2)),
            )
            chunks = [
                Chunk(
                    id=new_id("chk"),
                    workspace_id=job.workspace_id,
                    kb_id=job.kb_id,
                    document_id=document.id,
                    document_version_id=version.id,
                    ordinal=index,
                    text=text,
                    page=page,
                    section=section,
                )
                for index, (text, section, page) in enumerate(chunks_text)
            ]
            self.repository.replace_chunks(version.id, chunks)
            current_document = self.repository.get_document(document.id, workspace_id)
            if current_document is None or current_document.current_version_id != version.id:
                raise ConflictError("Document current version changed before READY publication")
            if fencing_token is not None:
                self.repository.assert_fencing_token(fencing_token, job.id)
            document.status = DocumentStatus.READY
            document.error = ""
            document.updated_at = utc_now()
            self.repository.save_document(document)
            self._set_job(job, JobStatus.SUCCEEDED, 100, "ready")
            self.events.emit(
                job.id,
                "run.completed",
                {"stage": "ready", "progress": 100, "document_id": document.id, "chunks": len(chunks)},
            )
        except FencingError:
            raise
        except Exception as exc:
            document = self.repository.get_document(job.document_id, job.workspace_id)
            if document is not None:
                document.status = DocumentStatus.FAILED
                document.error = str(exc)
                document.updated_at = utc_now()
                self.repository.save_document(document)
            self._set_job(job, JobStatus.FAILED, 100, "failed", str(exc))
            self.events.emit(job.id, "error", {"stage": job.stage, "message": str(exc)})
            raise

    def _set_job(
        self, job: IngestionJob, status: JobStatus, progress: int, stage: str, error: str = ""
    ) -> None:
        job.status = status
        job.progress = progress
        job.stage = stage
        job.error = error
        job.updated_at = utc_now()
        self.repository.save_ingestion_job(job)
