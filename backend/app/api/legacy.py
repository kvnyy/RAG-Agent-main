from __future__ import annotations

import json
import time

from fastapi import APIRouter, Depends, File, UploadFile
from fastapi.responses import PlainTextResponse
from pydantic import BaseModel

from ..domain.errors import NotFoundError
from ..domain.models import DocumentStatus, JobStatus, RunScope, WorkspaceContext
from ..plugins.legal_lease_risk.pack import LegalLeaseRiskPack
from .deps import context_dep
from .routes import _doc_out

legacy_router = APIRouter()


class LegacyChatRequest(BaseModel):
    user_input: str
    contract_text: str = ""
    history: list[dict] = []


class LegacyAskRequest(BaseModel):
    question: str
    top_k: int = 3
    history: list[dict] | None = None
    session_id: str | None = None
    source_file: str | list[str] | None = None


class LegacyFeedbackRequest(BaseModel):
    question: str
    answer: str
    risk: str | None = None
    source_file: str | None = None
    reason: str | None = None
    note: str | None = None
    session_id: str | None = None


@legacy_router.get("/health")
def health():
    return {"status": "ok"}


@legacy_router.get("/status")
def status(context: WorkspaceContext = Depends(context_dep)):
    from ..infrastructure.container import get_container

    container = get_container()
    chunks = 0
    for kb in container.knowledge.list(context, include_temporary=True):
        documents = container.repository.list_documents(kb.id, context.workspace_id)
        versions = [item.current_version_id for item in documents if item.current_version_id]
        chunks += len(container.repository.list_chunks_for_versions(versions))
    return {"chunks_loaded": chunks, "vector_dim": container.settings.embedding_dimensions}


@legacy_router.post("/chat")
def legacy_chat(
    request: LegacyChatRequest,
    context: WorkspaceContext = Depends(context_dep),
):
    if request.contract_text.strip() and any(
        word in request.user_input for word in ("合同", "条款", "审查", "分析", "风险", "预览", "扫描")
    ):
        result = LegalLeaseRiskPack().scan(request.contract_text)
        return {
            "answer": json.dumps(result, ensure_ascii=False),
            "tool_used": "legal_lease_risk.scan",
            "step_count": 1,
            "success": True,
            "sources": [],
        }
    answer = _legacy_ask(
        LegacyAskRequest(question=request.user_input, session_id="legacy-chat"),
        context,
    )
    return {
        "answer": answer["answer"],
        "tool_used": "rag.answer",
        "step_count": 1,
        "success": True,
        "sources": answer["sources"],
    }


@legacy_router.post("/ask")
def legacy_ask(
    request: LegacyAskRequest,
    context: WorkspaceContext = Depends(context_dep),
):
    return _legacy_ask(request, context)


@legacy_router.post("/ask/stream")
def legacy_ask_stream(
    request: LegacyAskRequest,
    context: WorkspaceContext = Depends(context_dep),
):
    result = _legacy_ask(request, context)
    return PlainTextResponse(
        result["answer"]
        + "\n<<<SOURCES>>>\n"
        + json.dumps({"sources": result["sources"]}, ensure_ascii=False)
    )


@legacy_router.post("/upload")
def legacy_upload(
    file: UploadFile = File(...),
    context: WorkspaceContext = Depends(context_dep),
):
    from ..infrastructure.container import get_container

    container = get_container()
    kb = _legacy_kb(container, context)
    document, job, duplicate = container.knowledge.upload(
        context,
        kb.id,
        file.filename or "unnamed",
        file.file.read(),
        file.content_type,
    )
    if job:
        _wait_job(container, job.id, context)
    container.indexing.create_build(context, kb.id, auto_activate=True)
    deadline = time.monotonic() + 120
    while time.monotonic() < deadline:
        refreshed = container.knowledge.get(context, kb.id)
        if refreshed.active_index_version_id:
            break
        time.sleep(0.2)
    parsed_key_document = container.repository.get_document(document.id, context.workspace_id)
    return {
        "message": "文件已上传" + ("（内容重复）" if duplicate else ""),
        "filename": document.filename,
        "chunks": 0,
        "chars": 0,
        "text": "",
        "document": _doc_out(parsed_key_document or document).model_dump(mode="json"),
    }


@legacy_router.get("/documents")
def legacy_documents(context: WorkspaceContext = Depends(context_dep)):
    from ..infrastructure.container import get_container

    container = get_container()
    documents = []
    total = 0
    for kb in container.knowledge.list(context):
        for document in container.knowledge.list_documents(context, kb.id):
            if document.status != DocumentStatus.READY:
                continue
            count = len(
                container.repository.list_chunks_for_versions(
                    [document.current_version_id] if document.current_version_id else []
                )
            )
            total += count
            documents.append(
                {
                    "filename": document.filename,
                    "chunks": count,
                    "size_bytes": document.size_bytes,
                }
            )
    return {"total_chunks": total, "documents": documents}


@legacy_router.delete("/documents/{filename}")
def legacy_delete_document(
    filename: str,
    context: WorkspaceContext = Depends(context_dep),
):
    from ..infrastructure.container import get_container

    container = get_container()
    for kb in container.knowledge.list(context):
        for document in container.repository.list_documents(kb.id, context.workspace_id):
            if document.filename == filename:
                container.knowledge.delete_document(context, kb.id, document.id)
                return {
                    "message": "删除成功",
                    "filename": filename,
                    "removed_chunks": 0,
                    "chunks_left": 0,
                }
    raise NotFoundError("文件不存在")


@legacy_router.post("/feedback")
def legacy_feedback(
    request: LegacyFeedbackRequest,
    context: WorkspaceContext = Depends(context_dep),
):
    from ..infrastructure.container import get_container

    container = get_container()
    feedback_id = container.repository.add_feedback(
        context.workspace_id,
        context.user_id,
        request.model_dump(),
    )
    return {"message": "反馈已记录", "id": feedback_id}


def _legacy_ask(request: LegacyAskRequest, context: WorkspaceContext) -> dict:
    from ..infrastructure.container import get_container

    container = get_container()
    kbs = [item for item in container.knowledge.list(context) if item.active_index_version_id]
    if not kbs:
        return {"answer": "知识库尚未建立索引，请先上传文档。", "sources": []}
    document_ids: list[str] = []
    if request.source_file:
        requested = (
            {request.source_file} if isinstance(request.source_file, str) else set(request.source_file)
        )
        for kb in kbs:
            document_ids.extend(
                item.id
                for item in container.repository.list_documents(kb.id, context.workspace_id)
                if item.filename in requested
            )
    scope = RunScope(
        knowledge_base_ids=[item.id for item in kbs],
        document_ids=list(dict.fromkeys(document_ids)),
    )
    run = container.chat.create_run(
        context,
        request.question,
        scope,
        session_id=request.session_id or "legacy",
    )
    deadline = time.monotonic() + 120
    while time.monotonic() < deadline:
        refreshed = container.chat.get_run(context, run.id)
        if refreshed.status in {"succeeded", "failed"}:
            if refreshed.status == "failed":
                return {"answer": f"问答失败：{refreshed.error}", "sources": []}
            return {
                "answer": refreshed.answer,
                "sources": [
                    {"content": item["quote"], "score": item["score"]} for item in refreshed.citations
                ],
            }
        time.sleep(0.1)
    return {"answer": "问答超时，请稍后重试。", "sources": []}


def _wait_job(container, job_id: str, context: WorkspaceContext) -> None:
    deadline = time.monotonic() + 120
    while time.monotonic() < deadline:
        job = container.repository.get_ingestion_job(job_id, context.workspace_id)
        if job and job.status in {JobStatus.SUCCEEDED, JobStatus.FAILED}:
            return
        time.sleep(0.1)


def _legacy_kb(container, context: WorkspaceContext):
    for kb in container.knowledge.list(context, include_temporary=False):
        if kb.name == "兼容知识库":
            return kb
    return container.knowledge.create(context, "兼容知识库", "旧接口上传的文档")
