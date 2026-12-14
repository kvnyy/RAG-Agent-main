from __future__ import annotations

from collections.abc import Mapping
from typing import Any


class DefaultMetadataExtractor:
    def __init__(self, enhancer=None):
        self.enhancer = enhancer

    def extract(self, raw, parsed) -> Mapping[str, Any]:
        metadata = {
            "filename": raw.filename,
            "mime_type": raw.mime_type,
            "size_bytes": raw.size_bytes,
            **dict(raw.source_metadata),
            **dict(parsed.metadata),
        }
        # Binary payloads and storage-only read configuration are not document metadata.
        metadata.pop("data", None)
        if self.enhancer is not None:
            enhanced = self.enhancer.extract(raw, parsed)
            metadata.update(dict(enhanced))
            metadata["metadata_enhancer"] = self.enhancer.__class__.__name__
        return metadata
