from __future__ import annotations

from .container import get_container


def run_event(event_type: str, payload: dict) -> None:
    if payload.get("_schema_version", "1.0") != "1.0":
        raise ValueError("Unsupported job envelope schema_version")
    get_container().runner(event_type, payload)
