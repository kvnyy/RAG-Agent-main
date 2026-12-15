from __future__ import annotations

import logging
import uuid
from contextlib import asynccontextmanager

from fastapi import FastAPI, Request
from fastapi.exceptions import RequestValidationError
from fastapi.middleware.cors import CORSMiddleware
from fastapi.responses import JSONResponse
from starlette.middleware.sessions import SessionMiddleware

from . import __version__
from .api.legacy import legacy_router
from .api.project_routes import router as project_router
from .api.routes import router
from .bootstrap.settings import Settings
from .domain.errors import DomainError
from .infrastructure.container import configure_container, get_container

logging.basicConfig(
    level=logging.INFO,
    format="%(asctime)s | %(levelname)s | %(name)s | %(message)s",
)
logger = logging.getLogger(__name__)


@asynccontextmanager
async def lifespan(app: FastAPI):
    container = get_container()
    container.start_background()
    app.state.container = container
    logger.info("RAG platform started: workspace=%s", container.settings.dev_workspace_id)
    yield
    container.close()


def create_app(settings: Settings | None = None) -> FastAPI:
    container = configure_container(settings)
    resolved = container.settings
    application = FastAPI(
        title="通用可配置 RAG 文档问答平台",
        version=__version__,
        lifespan=lifespan,
    )
    application.add_middleware(
        SessionMiddleware,
        secret_key=resolved.session_secret,
        session_cookie="rag_session",
        same_site="lax",
        https_only=resolved.is_production,
        max_age=8 * 60 * 60,
    )
    application.add_middleware(
        CORSMiddleware,
        allow_origins=list(resolved.cors_origins),
        allow_credentials=True,
        allow_methods=["*"],
        allow_headers=["*"],
        expose_headers=["Last-Event-ID"],
    )

    @application.middleware("http")
    async def request_id_middleware(request: Request, call_next):
        request_id = request.headers.get("X-Request-ID", uuid.uuid4().hex)
        request.state.request_id = request_id
        response = await call_next(request)
        response.headers["X-Request-ID"] = request_id
        if (
            request.method not in {"GET", "HEAD", "OPTIONS"}
            and request.url.path.startswith("/api/v1/")
            and not request.url.path.startswith("/api/v1/auth/")
        ):
            try:
                current_container = get_container()
                context = current_container.authorization.context_from_session(request.session)
                current_container.repository.add_audit(
                    context.workspace_id,
                    context.user_id,
                    f"http.{request.method.lower()}",
                    request.url.path,
                    "success" if response.status_code < 400 else "failed",
                    {"status_code": response.status_code, "request_id": request_id},
                )
            except Exception:
                logger.exception("审计写入失败")
        return response

    @application.exception_handler(DomainError)
    async def domain_error_handler(request: Request, exc: DomainError):
        return JSONResponse(
            status_code=exc.status_code,
            content={
                "code": exc.code,
                "message": str(exc),
                "details": {},
                "request_id": getattr(request.state, "request_id", ""),
            },
        )

    @application.exception_handler(RequestValidationError)
    async def validation_error_handler(request: Request, exc: RequestValidationError):
        return JSONResponse(
            status_code=422,
            content={
                "code": "validation_error",
                "message": "请求参数校验失败",
                "details": {"errors": exc.errors()},
                "request_id": getattr(request.state, "request_id", ""),
            },
        )

    @application.get("/")
    def root():
        return {
            "name": resolved.app_name,
            "version": __version__,
            "docs": "/docs",
            "api": "/api/v1",
        }

    application.include_router(router)
    application.include_router(project_router)
    application.include_router(legacy_router)
    return application


app = create_app()
