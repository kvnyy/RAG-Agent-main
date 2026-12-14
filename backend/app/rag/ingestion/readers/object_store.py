from __future__ import annotations

from pathlib import PurePosixPath

from ...contracts.documents import RawDocument, SourceReference


class ObjectStoreReader:
    def __init__(self, storage):
        self.storage = storage

    def read(self, source: SourceReference) -> RawDocument:
        if not source.storage_key:
            raise ValueError("ObjectStoreReader requires a storage key")
        metadata = dict(source.metadata)
        return RawDocument(
            source=source,
            filename=str(metadata.get("filename") or PurePosixPath(source.storage_key).name),
            mime_type=str(metadata.get("mime_type") or "application/octet-stream"),
            data=self.storage.get(source.storage_key),
            source_metadata=metadata,
        )
