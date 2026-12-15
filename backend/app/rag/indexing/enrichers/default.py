from __future__ import annotations

from dataclasses import replace


class DefaultChunkMetadataEnricher:
    def enrich(self, chunk, document_metadata):
        allowed = {
            key: value for key, value in document_metadata.items()
            if key in {
                "workspace_id", "kb_id", "document_id", "document_name", "tags", "title",
                "project_id", "build_id", "snapshot_id", "commit_sha", "path", "source_type",
            }
        }
        metadata = {**allowed, **dict(chunk.metadata), "enricher": "default"}
        return replace(chunk, metadata=metadata)
