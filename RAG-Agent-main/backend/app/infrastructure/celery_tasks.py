from __future__ import annotations

from .container import get_container


def run_event(event_type: str, payload: dict) -> None:
    get_container().runner(event_type, payload)
