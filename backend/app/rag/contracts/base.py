from __future__ import annotations

import hashlib
import json
from dataclasses import asdict, is_dataclass
from datetime import datetime, timezone
from typing import Any, Mapping

SCHEMA_VERSION = "1.0"
SENSITIVE_KEYS = {
    "api_key", "apikey", "authorization", "cookie", "document_content", "full_text",
    "password", "prompt", "raw_document", "secret", "session_secret", "token",
}


class ContractError(ValueError):
    def __init__(self, message: str, *, code: str = "contract_error", details: dict[str, Any] | None = None):
        super().__init__(message)
        self.code = code
        self.details = details or {}


def require_schema_version(value: str) -> None:
    if value != SCHEMA_VERSION:
        raise ContractError(
            f"Unsupported schema_version {value!r}; expected {SCHEMA_VERSION!r}",
            code="schema_version_incompatible",
        )


def _json_value(value: Any) -> Any:
    if is_dataclass(value):
        return _json_value(asdict(value))
    if isinstance(value, Mapping):
        return {str(key): _json_value(item) for key, item in sorted(value.items(), key=lambda pair: str(pair[0]))}
    if isinstance(value, (list, tuple)):
        return [_json_value(item) for item in value]
    if isinstance(value, (str, int, float, bool)) or value is None:
        return value
    return str(value)


def stable_hash(value: Any) -> str:
    payload = json.dumps(_json_value(value), ensure_ascii=False, sort_keys=True, separators=(",", ":"))
    return hashlib.sha256(payload.encode("utf-8")).hexdigest()


def redact(value: Any, key: str = "") -> Any:
    normalized = key.lower().replace("-", "_")
    if normalized in SENSITIVE_KEYS or any(normalized.endswith("_" + item) for item in SENSITIVE_KEYS):
        return "[redacted]"
    if isinstance(value, Mapping):
        return {str(item_key): redact(item, str(item_key)) for item_key, item in value.items()}
    if isinstance(value, (list, tuple)):
        return [redact(item) for item in value]
    if is_dataclass(value):
        return redact(asdict(value))
    return value


class TraceRecorder:
    def record(
        self,
        *,
        kind: str,
        name: str,
        version: str,
        config: Mapping[str, Any] | None = None,
        started_at: datetime | None = None,
        finished_at: datetime | None = None,
        duration_ms: float | None = None,
        input_count: int | None = None,
        output_count: int | None = None,
        fallback: str = "",
        error: ContractError | None = None,
        metadata: Mapping[str, Any] | None = None,
    ) -> dict[str, Any]:
        started = started_at or datetime.now(timezone.utc)
        safe_config = redact(dict(config or {}))
        return {
            "kind": kind,
            "name": name,
            "version": version,
            "config_hash": stable_hash(safe_config),
            "config": safe_config,
            "started_at": started.isoformat(),
            "finished_at": (finished_at or datetime.now(timezone.utc)).isoformat(),
            "duration_ms": duration_ms,
            "input_count": input_count,
            "output_count": output_count,
            "fallback": fallback,
            "error": ({"code": error.code, "message": str(error), "details": redact(error.details)} if error else None),
            "metadata": redact(dict(metadata or {})),
        }
