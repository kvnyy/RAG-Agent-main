from __future__ import annotations

from types import SimpleNamespace

import pytest

from backend.app.application.indexing import IndexService
from backend.app.domain.errors import FencingError
from backend.app.domain.models import IndexStatus, IndexVersion
from backend.app.infrastructure.cleanup import OrphanArtifactCleaner


class Repository:
    def __init__(self):
        self.index = IndexVersion("i", "w", "kb", IndexStatus.READY, "p", {})
        self.kb = SimpleNamespace(id="kb", active_index_version_id="old", updated_at=None)
        self.old = IndexVersion("old", "w", "kb", IndexStatus.ACTIVE, "p", {})
        self.valid_token = 2

    def get_index_version(self, index_id, _workspace_id):
        return self.index if index_id == "i" else self.old

    def get_knowledge_base(self, _kb_id, _workspace_id):
        return self.kb

    def assert_fencing_token(self, token, aggregate_id):
        if token != self.valid_token or aggregate_id != "i":
            raise FencingError("stale worker")

    def activate_index_version(self, index, previous, kb, fencing_token=None):
        self.assert_fencing_token(fencing_token, index.id)
        index.status = IndexStatus.ACTIVE
        previous.status = IndexStatus.SUPERSEDED
        kb.active_index_version_id = index.id


def service(repo):
    return IndexService(repo, None, None, None, SimpleNamespace(emit=lambda *_args: None))


def test_stale_index_worker_cannot_activate_over_old_active():
    repo = Repository()
    with pytest.raises(FencingError):
        service(repo).activate("i", "w", fencing_token=1)
    assert repo.kb.active_index_version_id == "old"
    assert repo.old.status == IndexStatus.ACTIVE
    assert repo.index.status == IndexStatus.READY


def test_current_index_worker_activation_remains_atomic():
    repo = Repository()
    service(repo).activate("i", "w", fencing_token=2)
    assert repo.kb.active_index_version_id == "i"
    assert repo.old.status == IndexStatus.SUPERSEDED



def test_orphan_cleaner_deletes_only_repository_vetted_candidates():
    deleted_indexes = []
    deleted_keys = []
    repository = SimpleNamespace(
        list_orphan_index_artifacts=lambda _cutoff: ["failed-old"],
        list_orphan_object_keys=lambda _cutoff: ["orphan/parsed.txt"],
    )
    storage = SimpleNamespace(delete=deleted_keys.append)
    vector = SimpleNamespace(delete_index=deleted_indexes.append)
    bm25 = SimpleNamespace(delete_index=deleted_indexes.append)
    result = OrphanArtifactCleaner(repository, storage, vector, bm25).run()
    assert result == {"indexes": 1, "objects": 1}
    assert deleted_indexes == ["failed-old", "failed-old"]
    assert deleted_keys == ["orphan/parsed.txt"]
