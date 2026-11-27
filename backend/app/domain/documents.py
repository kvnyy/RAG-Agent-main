from __future__ import annotations

import mimetypes

SUPPORTED_EXTENSIONS = {
    ".pdf",
    ".docx",
    ".txt",
    ".md",
    ".markdown",
    ".html",
    ".htm",
    ".csv",
    ".xlsx",
}


def detect_mime(filename: str, provided: str | None = None) -> str:
    guessed, _ = mimetypes.guess_type(filename)
    return provided or guessed or "application/octet-stream"
