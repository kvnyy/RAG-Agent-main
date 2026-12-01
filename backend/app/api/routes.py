from __future__ import annotations

import asyncio
import json
import secrets
from datetime import datetime, timezone
from typing import AsyncIterator

from fastapi import APIRouter, Depends, File, Header, HTTPException, Query, Request, UploadFile
from fastapi.responses import JSONResponse, RedirectResponse, StreamingResponse

from ..domain.errors import NotFoundError
from ..domain.models import IndexStatus, JobStatus, WorkspaceContext
from ..infrastructure.container import get_container
from .deps import admin_dep, browser_context_dep, container_dep, context_dep, editor_dep
from .schemas import (
    ChatRunCreate,
    ChatRunOut,
    ConfigProfileCreate,
    ConfigProfileUpdate,
    DocumentOut,
    FeedbackCreate,
    FeedbackOut,
    IndexBuildCreate,
    IndexOut,
    JobOut,
    KnowledgeBaseCreate,
    KnowledgeBaseOut,
    PromoteTemporaryRequest,
    SessionOut,
    TemporaryUploadOut,
    UploadBatchOut,
    UploadItem,
)

router = APIRouter(prefix="/api/v1")


def _kb_out(item) -> KnowledgeBaseOut:
    return KnowledgeBaseOut(
        id=item.id,
        workspace_id=item.workspace_id,
        name=item.name,
        description=item.description,
        is_temporary=item.is_temporary,
        expires_at=item.expires_at,
        active_index_version_id=item.active_index_version_id,
        created_at=item.created_at,
        updated_at=item.updated_at,
    )


def _doc_out(item) -> DocumentOut:
    return DocumentOut(
        id=item.id,
        workspace_id=item.workspace_id,
        kb_id=item.kb_id,
        filename=item.filename,
        mime_type=item.mime_type,
        size_bytes=item.size_bytes,
        content_hash=item.content_hash,
        status=item.status.value,
        current_version_id=item.current_version_id,
        error=item.error,
        metadata=item.metadata,
        created_at=item.created_at,
        updated_at=item.updated_at,
    )


def _job_out(item) -> JobOut:
    return JobOut(
        id=item.id,
        workspace_id=item.workspace_id,
        kb_id=item.kb_id,
        document_id=item.document_id,
        status=item.status.value,
        progress=item.progress,
        stage=item.stage,
        error=item.error,
        created_at=item.created_at,
        updated_at=item.updated_at,
    )


def _index_out(item) -> IndexOut:
    return IndexOut(
        id=item.id,
        workspace_id=item.workspace_id,
        kb_id=item.kb_id,
        status=item.status.value,
        profile_id=item.profile_id,
        profile_snapshot=item.profile_snapshot,
        manifest=item.manifest,
        created_at=item.created_at,
        activated_at=item.activated_at,
        error=item.error,
    )


def _run_out(item) -> ChatRunOut:
    snapshot = (item.scope or {}).get("_config_snapshot", {})
    model_meta = snapshot.get("model", {})
    duration_ms = None
    if item.completed_at:
        duration_ms = max(
            0,
            int((item.completed_at - item.created_at).total_seconds() * 1000),
        )
    return ChatRunOut(
        id=item.id,
        workspace_id=item.workspace_id,
        session_id=item.session_id,
        user_id=item.user_id,
        question=item.question,
        status=item.status,
        config_snapshot_id=item.config_snapshot_id,
        answer=item.answer,
        citations=item.citations,
        error=item.error,
        created_at=item.created_at,
        completed_at=item.completed_at,
        generation_mode=model_meta.get("generation_mode", "local"),
        model_name=model_meta.get("model_name", "本地知识引擎"),
        model_backend=model_meta.get("backend", "extractive"),
        duration_ms=duration_ms,
    )


@router.get("/auth/login")
def oidc_login(request: Request):
    container = get_container()
    if container.settings.auth_mode.lower() in {"dev", "disabled"}:
        return RedirectResponse(container.settings.frontend_url)
    state, verifier = container.oidc_client.new_state()
    request.session["oidc_state"] = state
    request.session["oidc_verifier"] = verifier
    return RedirectResponse(container.oidc_client.authorization_url(state, verifier))


@router.get("/auth/callback")
def oidc_callback(
    request: Request,
    code: str = Query(...),
    state: str = Query(...),
):
    container = get_container()
    if state != request.session.get("oidc_state"):
        raise HTTPException(status_code=400, detail="OIDC state 校验失败")
    verifier = request.session.pop("oidc_verifier", "")
    request.session.pop("oidc_state", None)
    claims = container.oidc_client.exchange_code(code, verifier)
    request.session["identity"] = container.authorization.new_session_identity(claims)
    request.session["csrf"] = secrets.token_urlsafe(24)
    return RedirectResponse(container.settings.frontend_url)


@router.get("/auth/session", response_model=SessionOut)
def session_info(context: WorkspaceContext = Depends(browser_context_dep)):
    container = get_container()
    return SessionOut(
        authenticated=True,
        auth_mode=container.settings.auth_mode,
        workspace_id=context.workspace_id,
        user_id=context.user_id,
        display_name=context.display_name,
        role=context.role.value,
        csrf_token=context.csrf_token,
    )


@router.post("/auth/logout")
def logout(request: Request, context: WorkspaceContext = Depends(browser_context_dep)):
    del context
    request.session.clear()
    return {"status": "logged_out"}


@router.get("/health/live")
def live():
    return {"status": "ok", "time": datetime.now(timezone.utc)}


@router.get("/health/ready")
def ready(container=Depends(container_dep)):
    storage_ok = container.storage.ping()
    vector_ok = container.vector_index.health()
    status_code = 200 if storage_ok and vector_ok else 503
    return JSONResponse(
        status_code=status_code,
        content={
            "status": "ready" if status_code == 200 else "degraded",
            "storage": storage_ok,
            "vector": vector_ok,
        },
    )


@router.get("/capabilities")
def capabilities(_: WorkspaceContext = Depends(context_dep), container=Depends(container_dep)):
    return container.capabilities()


@router.post("/knowledge-bases", response_model=KnowledgeBaseOut, status_code=201)
def create_knowledge_base(
    payload: KnowledgeBaseCreate,
    context: WorkspaceContext = Depends(editor_dep),
    container=Depends(container_dep),
):
    return _kb_out(container.knowledge.create(context, payload.name, payload.description))


@router.get("/knowledge-bases", response_model=list[KnowledgeBaseOut])
def list_knowledge_bases(
    include_temporary: bool = True,
    context: WorkspaceContext = Depends(context_dep),
    container=Depends(container_dep),
):
    return [_kb_out(item) for item in container.knowledge.list(context, include_temporary)]


@router.get("/knowledge-bases/{kb_id}", response_model=KnowledgeBaseOut)
def get_knowledge_base(
    kb_id: str,
    context: WorkspaceContext = Depends(context_dep),
    container=Depends(container_dep),
):
    return _kb_out(container.knowledge.get(context, kb_id))


@router.delete("/knowledge-bases/{kb_id}", status_code=204)
def delete_knowledge_base(
    kb_id: str,
    context: WorkspaceContext = Depends(admin_dep),
    container=Depends(container_dep),
):
    container.knowledge.delete(context, kb_id)
    return None


@router.post("/knowledge-bases/{kb_id}/documents", response_model=UploadBatchOut, status_code=202)
async def upload_documents(
    kb_id: str,
    files: list[UploadFile] = File(...),
    context: WorkspaceContext = Depends(editor_dep),
    container=Depends(container_dep),
):
    items: list[UploadItem] = []
    for file in files:
        data = await file.read()
        document, job, duplicate = container.knowledge.upload(
            context,
            kb_id,
            file.filename or "unnamed",
            data,
            file.content_type,
        )
        items.append(
            UploadItem(
                document=_doc_out(document),
                job=_job_out(job) if job else None,
                duplicate=duplicate,
            )
        )
    return UploadBatchOut(knowledge_base_id=kb_id, items=items)


@router.post("/temporary-attachments", response_model=TemporaryUploadOut, status_code=202)
async def upload_temporary(
    files: list[UploadFile] = File(...),
    context: WorkspaceContext = Depends(editor_dep),
    container=Depends(container_dep),
):
    kb = container.knowledge.create(
        context,
        f"临时附件 {datetime.now().strftime('%Y-%m-%d %H:%M:%S')}",
        "问答页临时上传，按 TTL 自动清理",
        temporary=True,
    )
    items: list[UploadItem] = []
    for file in files:
        document, job, duplicate = container.knowledge.upload(
            context,
            kb.id,
            file.filename or "unnamed",
            await file.read(),
            file.content_type,
        )
        items.append(
            UploadItem(
                document=_doc_out(document),
                job=_job_out(job) if job else None,
                duplicate=duplicate,
            )
        )
    return TemporaryUploadOut(
        knowledge_base_id=kb.id,
        expires_at=kb.expires_at,
        items=items,
    )


@router.post("/temporary-attachments/promote", response_model=KnowledgeBaseOut)
def promote_temporary(
    payload: PromoteTemporaryRequest,
    context: WorkspaceContext = Depends(editor_dep),
    container=Depends(container_dep),
):
    return _kb_out(
        container.knowledge.promote_temporary(
            context,
            payload.temporary_kb_id,
            payload.target_name,
        )
    )


@router.get("/knowledge-bases/{kb_id}/documents", response_model=list[DocumentOut])
def list_documents(
    kb_id: str,
    context: WorkspaceContext = Depends(context_dep),
    container=Depends(container_dep),
):
    return [_doc_out(item) for item in container.knowledge.list_documents(context, kb_id)]


@router.delete("/knowledge-bases/{kb_id}/documents/{document_id}", status_code=204)
def delete_document(
    kb_id: str,
    document_id: str,
    context: WorkspaceContext = Depends(admin_dep),
    container=Depends(container_dep),
):
    container.knowledge.delete_document(context, kb_id, document_id)
    return None


@router.get("/ingestion-jobs/{job_id}", response_model=JobOut)
def get_ingestion_job(
    job_id: str,
    context: WorkspaceContext = Depends(context_dep),
    container=Depends(container_dep),
):
    job = container.repository.get_ingestion_job(job_id, context.workspace_id)
    if job is None:
        raise NotFoundError("解析任务不存在")
    return _job_out(job)


@router.get("/ingestion-jobs/{job_id}/events")
def ingestion_events(
    job_id: str,
    request: Request,
    last_event_id: str | None = Header(default=None),
    context: WorkspaceContext = Depends(context_dep),
    container=Depends(container_dep),
):
    job = container.repository.get_ingestion_job(job_id, context.workspace_id)
    if job is None:
        raise NotFoundError("解析任务不存在")
    start = int(last_event_id or 0)
    return StreamingResponse(
        _event_stream(
            container,
            job_id,
            start,
            lambda: (
                container.repository.get_ingestion_job(job_id, context.workspace_id).status
                in {JobStatus.SUCCEEDED, JobStatus.FAILED, JobStatus.CANCELLED}
            ),
        ),
        media_type="text/event-stream",
    )


@router.post("/knowledge-bases/{kb_id}/index-builds", response_model=IndexOut, status_code=202)
def build_index(
    kb_id: str,
    payload: IndexBuildCreate,
    context: WorkspaceContext = Depends(editor_dep),
    container=Depends(container_dep),
):
    return _index_out(
        container.indexing.create_build(
            context,
            kb_id,
            payload.profile_id,
            payload.auto_activate,
        )
    )


@router.get("/knowledge-bases/{kb_id}/index-versions", response_model=list[IndexOut])
def list_index_versions(
    kb_id: str,
    context: WorkspaceContext = Depends(context_dep),
    container=Depends(container_dep),
):
    container.knowledge.get(context, kb_id)
    return [
        _index_out(item) for item in container.repository.list_index_versions(kb_id, context.workspace_id)
    ]


@router.post(
    "/knowledge-bases/{kb_id}/index-versions/{version_id}/activate",
    response_model=IndexOut,
)
def activate_index(
    kb_id: str,
    version_id: str,
    context: WorkspaceContext = Depends(editor_dep),
    container=Depends(container_dep),
):
    del kb_id
    return _index_out(container.indexing.activate(version_id, context.workspace_id))


@router.get("/index-builds/{index_id}", response_model=IndexOut)
def get_index_build(
    index_id: str,
    context: WorkspaceContext = Depends(context_dep),
    container=Depends(container_dep),
):
    index = container.repository.get_index_version(index_id, context.workspace_id)
    if index is None:
        raise NotFoundError("索引版本不存在")
    return _index_out(index)


@router.get("/index-builds/{index_id}/events")
def index_events(
    index_id: str,
    last_event_id: str | None = Header(default=None),
    context: WorkspaceContext = Depends(context_dep),
    container=Depends(container_dep),
):
    index = container.repository.get_index_version(index_id, context.workspace_id)
    if index is None:
        raise NotFoundError("索引版本不存在")
    start = int(last_event_id or 0)
    return StreamingResponse(
        _event_stream(
            container,
            index_id,
            start,
            lambda: (
                container.repository.get_index_version(index_id, context.workspace_id).status
                in {IndexStatus.READY, IndexStatus.ACTIVE, IndexStatus.FAILED}
            ),
        ),
        media_type="text/event-stream",
    )


@router.post("/config-profiles", response_model=dict, status_code=201)
def create_config_profile(
    payload: ConfigProfileCreate,
    context: WorkspaceContext = Depends(admin_dep),
    container=Depends(container_dep),
):
    profile = container.config.create(
        context,
        payload.profile_type,
        payload.name,
        payload.config,
        payload.secrets,
        payload.activate,
    )
    return container.config.get(context, profile.id)


@router.put("/config-profiles/{profile_id}", response_model=dict)
def update_config_profile(
    profile_id: str,
    payload: ConfigProfileUpdate,
    context: WorkspaceContext = Depends(admin_dep),
    container=Depends(container_dep),
):
    updated = container.config.update(
        context,
        profile_id,
        payload.config,
        payload.secrets,
        payload.activate,
    )
    return container.config.get(context, updated.id)


@router.get("/config-profiles")
def list_config_profiles(
    profile_type: str | None = None,
    context: WorkspaceContext = Depends(context_dep),
    container=Depends(container_dep),
):
    return container.config.list(context, profile_type)


@router.post("/config-profiles/{profile_id}/activate")
def activate_config_profile(
    profile_id: str,
    context: WorkspaceContext = Depends(admin_dep),
    container=Depends(container_dep),
):
    return container.config.activate(context, profile_id)


@router.post("/config-profiles/{profile_id}/validate")
def validate_config_profile(
    profile_id: str,
    context: WorkspaceContext = Depends(admin_dep),
    container=Depends(container_dep),
):
    return container.config.validate(context, profile_id)


@router.delete("/config-profiles/{profile_id}", status_code=204)
def delete_config_profile(
    profile_id: str,
    context: WorkspaceContext = Depends(admin_dep),
    container=Depends(container_dep),
):
    container.config.delete(context, profile_id)
    return None


@router.post("/chat/runs", response_model=ChatRunOut, status_code=202)
def create_chat_run(
    payload: ChatRunCreate,
    context: WorkspaceContext = Depends(context_dep),
    container=Depends(container_dep),
):
    from ..domain.models import RunScope

    scope = RunScope(
        knowledge_base_ids=payload.scope.knowledge_base_ids,
        document_ids=payload.scope.document_ids,
        temporary_knowledge_base_ids=payload.scope.temporary_knowledge_base_ids,
        tags=payload.scope.tags,
    )
    run = container.chat.create_run(
        context,
        payload.question,
        scope,
        payload.session_id,
        payload.profile_overrides,
        payload.max_context_tokens,
    )
    return _run_out(run)


@router.get("/chat/sessions/{session_id}/runs", response_model=list[ChatRunOut])
def list_chat_session_runs(
    session_id: str,
    limit: int = Query(default=50, ge=1, le=100),
    context: WorkspaceContext = Depends(context_dep),
    container=Depends(container_dep),
):
    return [_run_out(item) for item in container.chat.list_session_runs(context, session_id, limit)]


@router.get("/chat/runs/{run_id}", response_model=ChatRunOut)
def get_chat_run(
    run_id: str,
    context: WorkspaceContext = Depends(context_dep),
    container=Depends(container_dep),
):
    return _run_out(container.chat.get_run(context, run_id))


@router.get("/chat/runs/{run_id}/events")
def chat_run_events(
    run_id: str,
    last_event_id: str | None = Header(default=None),
    context: WorkspaceContext = Depends(context_dep),
    container=Depends(container_dep),
):
    container.chat.get_run(context, run_id)
    start = int(last_event_id or 0)
    return StreamingResponse(
        _event_stream(
            container,
            run_id,
            start,
            lambda: (
                container.repository.get_chat_run(run_id, context.workspace_id).status
                in {"succeeded", "failed", "cancelled"}
            ),
        ),
        media_type="text/event-stream",
    )


@router.post("/feedback", response_model=FeedbackOut, status_code=201)
def submit_feedback(
    payload: FeedbackCreate,
    context: WorkspaceContext = Depends(context_dep),
    container=Depends(container_dep),
):
    if payload.run_id:
        container.chat.get_run(context, payload.run_id)
    feedback_id = container.repository.add_feedback(
        context.workspace_id,
        context.user_id,
        payload.model_dump(),
    )
    return FeedbackOut(id=feedback_id)


@router.get("/workspace")
def workspace_info(context: WorkspaceContext = Depends(context_dep)):
    return {
        "workspace_id": context.workspace_id,
        "user_id": context.user_id,
        "display_name": context.display_name,
        "role": context.role.value,
    }


async def _event_stream(container, run_id: str, start: int, is_done) -> AsyncIterator[str]:
    cursor = start
    deadline = asyncio.get_running_loop().time() + 300
    while asyncio.get_running_loop().time() < deadline:
        events = container.repository.list_run_events(run_id, cursor)
        for event in events:
            cursor = event.sequence
            payload = json.dumps(event.data, ensure_ascii=False)
            yield f"id: {event.sequence}\nevent: {event.event_type}\ndata: {payload}\n\n"
        if is_done():
            if not events:
                break
        await asyncio.sleep(0.35)
    yield "event: stream.end\ndata: {}\n\n"
