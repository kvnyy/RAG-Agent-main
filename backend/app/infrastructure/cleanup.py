from __future__ import annotations

from datetime import datetime, timedelta

from ..domain.models import utc_now


class OrphanArtifactCleaner:
    """Conservative cleanup; published or referenced artifacts are never candidates."""

    def __init__(self, repository, storage, vector_index, bm25_index, *, safety_hours: int = 24):
        self.repository = repository
        self.storage = storage
        self.vector_index = vector_index
        self.bm25_index = bm25_index
        self.safety_window = timedelta(hours=max(1, safety_hours))

    def run(self, *, now: datetime | None = None) -> dict[str, int]:
        cutoff = (now or utc_now()) - self.safety_window
        index_ids = self.repository.list_orphan_index_artifacts(cutoff)
        for index_id in index_ids:
            self.vector_index.delete_index(index_id)
            if self.bm25_index is not None:
                self.bm25_index.delete_index(index_id)
        keys = self.repository.list_orphan_object_keys(cutoff)
        for key in keys:
            self.storage.delete(key)
        return {"indexes": len(index_ids), "objects": len(keys)}
