from __future__ import annotations

from pathlib import Path

import pytest
from sqlalchemy.exc import IntegrityError

from backend.app.domain.models import Chunk, IndexStatus, IndexVersion
from backend.app.infrastructure.database import (
    ChunkModel,
    IndexVersionModel,
    KnowledgeBaseModel,
    create_database,
)
from backend.app.infrastructure.repositories import SqlAlchemyRepository


def setup_repository(tmp_path):
    _engine, sessions = create_database(f"sqlite:///{tmp_path / 'migration.db'}")
    repository = SqlAlchemyRepository(sessions)
    with sessions() as session:
        session.add(KnowledgeBaseModel(id="kb", workspace_id="w", name="kb"))
        session.commit()
    return repository, sessions


def owned(index_id="idx-a", ordinal=0):
    return Chunk.create_index_owned(
        index_version_id=index_id, workspace_id="w", kb_id="kb", document_id="d",
        document_version_id="v", ordinal=ordinal, text="text", chunker_hash="chunker",
    )


def test_legacy_and_phase_b_partial_unique_constraints_allow_null_isolation(tmp_path):
    repository, sessions = setup_repository(tmp_path)
    repository.replace_chunks("v", [Chunk("legacy", "w", "kb", "d", "v", 0, "legacy")])
    repository.replace_index_chunks("idx-a", [owned()])
    repository.replace_index_chunks("idx-b", [owned("idx-b")])
    assert repository.get_chunks(["legacy"]).get("legacy").index_version_id is None
    assert len(repository.list_index_chunks("idx-a")) == 1
    assert len(repository.list_index_chunks("idx-b")) == 1
    with sessions() as session:
        session.add(ChunkModel(
            id="duplicate", workspace_id="w", kb_id="kb", document_id="d",
            document_version_id="v", ordinal=0, text="duplicate", index_version_id=None,
        ))
        with pytest.raises(IntegrityError):
            session.commit()
        session.rollback()
    with sessions() as session:
        session.add(ChunkModel(
            id="duplicate-owned", workspace_id="w", kb_id="kb", document_id="d",
            document_version_id="v", ordinal=0, text="duplicate", index_version_id="idx-a",
        ))
        with pytest.raises(IntegrityError):
            session.commit()
        session.rollback()


def test_one_active_index_per_kb_and_sequential_activation(tmp_path):
    repository, sessions = setup_repository(tmp_path)
    for index_id in ("old", "new"):
        repository.save_index_version(IndexVersion(index_id, "w", "kb", IndexStatus.READY, "p", {}))
    kb = repository.get_knowledge_base("kb", "w")
    old = repository.get_index_version("old", "w")
    repository.activate_index_version(old, None, kb)
    kb = repository.get_knowledge_base("kb", "w")
    new = repository.get_index_version("new", "w")
    repository.activate_index_version(new, old, kb)
    assert repository.get_index_version("old", "w").status == IndexStatus.SUPERSEDED
    assert repository.get_index_version("new", "w").status == IndexStatus.ACTIVE
    with sessions() as session:
        session.add(IndexVersionModel(id="illegal", workspace_id="w", kb_id="kb", status="active"))
        with pytest.raises(IntegrityError):
            session.commit()
        session.rollback()

