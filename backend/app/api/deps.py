from __future__ import annotations

from fastapi import Depends, Header, HTTPException, Request

from ..application.common import require_role
from ..domain.errors import PermissionDeniedError
from ..domain.models import Role, WorkspaceContext
from ..infrastructure.container import ApplicationContainer, get_container


def container_dep() -> ApplicationContainer:
    return get_container()


def context_dep(
    request: Request,
    authorization: str | None = Header(default=None),
    x_csrf_token: str | None = Header(default=None),
) -> WorkspaceContext:
    container = get_container()
    auth = container.authorization
    if authorization and authorization.lower().startswith("bearer "):
        return auth.context_from_bearer(authorization.split(" ", 1)[1].strip())
    context = auth.context_from_session(request.session)
    if container.settings.auth_mode.lower() not in {"dev", "disabled"} and request.method not in {
        "GET",
        "HEAD",
        "OPTIONS",
    }:
        expected = request.session.get("csrf", "")
        if not expected or x_csrf_token != expected:
            raise PermissionDeniedError("CSRF Token 无效")
    return context


def editor_dep(context: WorkspaceContext = Depends(context_dep)) -> WorkspaceContext:
    require_role(context, Role.EDITOR)
    return context


def admin_dep(context: WorkspaceContext = Depends(context_dep)) -> WorkspaceContext:
    require_role(context, Role.WORKSPACE_ADMIN)
    return context


def browser_context_dep(request: Request) -> WorkspaceContext:
    try:
        return get_container().authorization.context_from_session(request.session)
    except PermissionDeniedError as exc:
        raise HTTPException(status_code=401, detail=str(exc)) from exc
