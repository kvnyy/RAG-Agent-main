from __future__ import annotations

from backend.app.infrastructure.database import (
    DocumentVersionModel,
    IndexVersionModel,
    IndexVersionSourceModel,
    create_database,
)
from backend.app.rag.contracts.indexing import IndexInput
from scripts.migrate_rag_index_inputs import backfill_index_inputs


def test_backfill_requires_trusted_manifest_and_marks_unrecoverable_building(tmp_path):
    engine, sessions = create_database(f"sqlite:///{tmp_path / 'backfill.db'}")
    frozen = IndexInput.create(["v1"], {"v1": "a" * 64}, {"chunk_size": 100})
    with sessions() as session:
        session.add(DocumentVersionModel(
            id="v1", document_id="d1", version=1, storage_key="raw", canonical_hash="a" * 64,
        ))
        session.add(IndexVersionModel(
            id="trusted", workspace_id="w", kb_id="kb", status="ready", profile_id="p",
            profile_snapshot=frozen.profile, input_hash=frozen.input_hash,
            manifest_json={
                "document_version_ids": ["v1"], "canonical_hashes": {"v1": "a" * 64},
                "profile": frozen.profile, "input_hash": frozen.input_hash,
            },
        ))
        session.add(IndexVersionModel(
            id="missing", workspace_id="w", kb_id="kb", status="building", profile_id="p",
            profile_snapshot={}, input_hash="", manifest_json={},
        ))
        session.commit()
    dry = backfill_index_inputs(sessions)
    assert dry["backfilled"] == ["trusted"]
    with sessions() as session:
        assert session.get(IndexVersionModel, "missing").status == "building"
        assert session.get(IndexVersionSourceModel, ("trusted", "v1")) is None
    applied = backfill_index_inputs(sessions, apply=True)
    assert applied["backfilled"] == ["trusted"]
    assert applied["rebuild_required"] == ["missing"]
    with sessions() as session:
        source = session.get(IndexVersionSourceModel, ("trusted", "v1"))
        assert source is not None and source.position == 0
        assert session.get(IndexVersionModel, "trusted").input_source == "legacy_observed"
        assert session.get(IndexVersionModel, "missing").status == "failed"
    repeated = backfill_index_inputs(sessions, apply=True)
    assert repeated["backfilled"] == []
    engine.dispose()
