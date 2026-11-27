from __future__ import annotations

import base64
import hashlib
import secrets
from dataclasses import dataclass
from urllib.parse import urlencode

import httpx

from ..bootstrap.settings import Settings
from ..domain.errors import PermissionDeniedError, ValidationError
from ..domain.models import Role, WorkspaceContext


@dataclass(slots=True)
class OIDCConfiguration:
    issuer: str
    authorization_endpoint: str
    token_endpoint: str
    userinfo_endpoint: str
    end_session_endpoint: str = ""


class OIDCClient:
    def __init__(self, settings: Settings):
        self.settings = settings
        self._configuration: OIDCConfiguration | None = None

    @property
    def configuration(self) -> OIDCConfiguration:
        if self._configuration is not None:
            return self._configuration
        if not self.settings.oidc_issuer or not self.settings.oidc_client_id:
            raise ValidationError("OIDC 尚未配置")
        url = self.settings.oidc_issuer.rstrip("/") + "/.well-known/openid-configuration"
        response = httpx.get(url, timeout=10)
        response.raise_for_status()
        payload = response.json()
        self._configuration = OIDCConfiguration(
            issuer=payload["issuer"],
            authorization_endpoint=payload["authorization_endpoint"],
            token_endpoint=payload["token_endpoint"],
            userinfo_endpoint=payload["userinfo_endpoint"],
            end_session_endpoint=payload.get("end_session_endpoint", ""),
        )
        return self._configuration

    def authorization_url(self, state: str, code_verifier: str) -> str:
        challenge = (
            base64.urlsafe_b64encode(hashlib.sha256(code_verifier.encode("ascii")).digest())
            .decode("ascii")
            .rstrip("=")
        )
        params = {
            "response_type": "code",
            "client_id": self.settings.oidc_client_id,
            "redirect_uri": self.settings.oidc_redirect_uri,
            "scope": "openid profile email",
            "state": state,
            "code_challenge": challenge,
            "code_challenge_method": "S256",
        }
        return f"{self.configuration.authorization_endpoint}?{urlencode(params)}"

    def exchange_code(self, code: str, code_verifier: str) -> dict:
        data = {
            "grant_type": "authorization_code",
            "code": code,
            "redirect_uri": self.settings.oidc_redirect_uri,
            "client_id": self.settings.oidc_client_id,
            "code_verifier": code_verifier,
        }
        if self.settings.oidc_client_secret:
            data["client_secret"] = self.settings.oidc_client_secret
        response = httpx.post(self.configuration.token_endpoint, data=data, timeout=15)
        response.raise_for_status()
        tokens = response.json()
        access_token = tokens.get("access_token")
        if not access_token:
            raise ValidationError("OIDC 未返回 access_token")
        user_response = httpx.get(
            self.configuration.userinfo_endpoint,
            headers={"Authorization": f"Bearer {access_token}"},
            timeout=15,
        )
        user_response.raise_for_status()
        claims = user_response.json()
        claims["_tokens"] = tokens
        return claims

    @staticmethod
    def new_state() -> tuple[str, str]:
        state = secrets.token_urlsafe(24)
        verifier = secrets.token_urlsafe(48)
        return state, verifier


class AuthorizationService:
    def __init__(self, settings: Settings, oidc_client: OIDCClient):
        self.settings = settings
        self.oidc_client = oidc_client

    def dev_context(self) -> WorkspaceContext:
        return WorkspaceContext(
            workspace_id=self.settings.dev_workspace_id,
            user_id="local-admin",
            role=Role.PLATFORM_ADMIN,
            display_name="本地管理员",
        )

    def context_from_session(self, session: dict) -> WorkspaceContext:
        if self.settings.auth_mode.lower() in {"dev", "disabled"}:
            return self.dev_context()
        identity = session.get("identity")
        if not identity:
            raise PermissionDeniedError("尚未登录")
        role_value = identity.get("role", self.settings.oidc_default_role)
        try:
            role = Role(role_value)
        except ValueError:
            role = Role.VIEWER
        return WorkspaceContext(
            workspace_id=identity.get(
                "workspace_id",
                self.settings.oidc_default_workspace_id,
            ),
            user_id=str(identity.get("sub") or identity.get("email") or "oidc-user"),
            role=role,
            display_name=str(identity.get("name", "")),
            csrf_token=session.get("csrf", ""),
        )

    def context_from_bearer(self, token: str) -> WorkspaceContext:
        if not self.settings.auth_jwt_secret:
            raise PermissionDeniedError("未配置 Bearer JWT 验证密钥")
        try:
            import jwt
        except ImportError as exc:
            raise PermissionDeniedError("JWT 验证组件未安装") from exc
        try:
            claims = jwt.decode(
                token,
                self.settings.auth_jwt_secret,
                algorithms=["HS256"],
                audience=self.settings.oidc_client_id or None,
            )
        except Exception as exc:
            raise PermissionDeniedError("Bearer Token 无效") from exc
        try:
            role = Role(claims.get("role", Role.VIEWER.value))
        except ValueError as exc:
            raise PermissionDeniedError("Bearer Token 角色非法") from exc
        workspace_id = claims.get("workspace_id", self.settings.oidc_default_workspace_id)
        if not workspace_id:
            raise PermissionDeniedError("Bearer Token 缺少工作区")
        return WorkspaceContext(
            workspace_id=workspace_id,
            user_id=str(claims.get("sub", "api-client")),
            role=role,
        )

    def new_session_identity(self, claims: dict) -> dict:
        return {
            "sub": claims.get("sub"),
            "name": claims.get("name", claims.get("preferred_username", "")),
            "email": claims.get("email", ""),
            "workspace_id": claims.get("workspace_id", self.settings.oidc_default_workspace_id),
            "role": claims.get("role", self.settings.oidc_default_role),
        }
