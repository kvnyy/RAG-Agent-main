from __future__ import annotations

import argparse
import json
import os
import sys
from collections.abc import Iterable
from pathlib import Path

from sqlalchemy import create_engine, select
from sqlalchemy.orm import Session, sessionmaker

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from backend.app.infrastructure.database import (  # noqa: E402
    DocumentVersionModel,
    IndexVersionModel,
    IndexVersionSourceModel,
)
from backend.app.rag.contracts.indexing import IndexInput  # noqa: E402


def _trusted_input(row: IndexVersionModel, session: Session) -> IndexInput | None:
    """Accept only a self-consistent persisted Manifest, never current document membership."""
    manifest = dict(row.manifest_json or {})
    nested = manifest.get("index_input") or {}
    version_ids = manifest.get("document_version_ids") or nested.get("document_version_ids")
    hashes = manifest.get("canonical_hashes") or nested.get("canonical_hashes")
    profile = manifest.get("profile") or nested.get("profile")
    input_hash = row.input_hash or manifest.get("input_hash") or nested.get("input_hash")
    if not version_ids or not isinstance(hashes, dict) or not isinstance(profile, dict) or not input_hash:
        return None
    if set(version_ids) != set(hashes):
        return None
    versions = session.scalars(
        select(DocumentVersionModel).where(DocumentVersionModel.id.in_(version_ids))
    ).all()
    by_id = {item.id: item for item in versions}
    if set(by_id) != set(version_ids):
        return None
    if any((by_id[item].canonical_hash or by_id[item].text_hash) != hashes[item] for item in version_ids):
        return None
    try:
        frozen = IndexInput.create(list(version_ids), hashes, profile)
    except (TypeError, ValueError):
        return None
    return frozen if frozen.input_hash == input_hash else None


def backfill_index_inputs(sessions: sessionmaker, *, apply: bool = False) -> dict:
    report = {"backfilled": [], "rebuild_required": [], "skipped": [], "applied": apply}
    with sessions() as session:
        rows = session.scalars(select(IndexVersionModel).order_by(IndexVersionModel.created_at)).all()
        for row in rows:
            existing = session.scalars(
                select(IndexVersionSourceModel).where(
                    IndexVersionSourceModel.index_version_id == row.id
                )
            ).first()
            if existing is not None:
                report["skipped"].append({"index_id": row.id, "reason": "sources_already_present"})
                continue
            frozen = _trusted_input(row, session)
            if frozen is None:
                if row.status == "building":
                    report["rebuild_required"].append(row.id)
                    if apply:
                        row.status = "failed"
                        row.error = "Rebuild required: no trusted frozen index input or complete Manifest"
                        row.input_source = "legacy_missing"
                else:
                    report["skipped"].append({"index_id": row.id, "reason": "no_trusted_manifest"})
                continue
            report["backfilled"].append(row.id)
            if apply:
                for position, version_id in enumerate(frozen.document_version_ids):
                    session.add(IndexVersionSourceModel(
                        index_version_id=row.id,
                        document_version_id=version_id,
                        position=position,
                        canonical_hash=frozen.canonical_hashes[version_id],
                    ))
                row.input_source = "legacy_observed"
        if apply:
            session.commit()
        else:
            session.rollback()
    return report


def main(argv: Iterable[str] | None = None) -> int:
    parser = argparse.ArgumentParser(description="Backfill frozen index inputs only from trusted Manifests.")
    parser.add_argument("--database-url", default=os.getenv("DATABASE_URL", ""))
    parser.add_argument("--apply", action="store_true", help="Commit changes; default is read-only dry-run.")
    args = parser.parse_args(argv)
    if not args.database_url:
        parser.error("--database-url or DATABASE_URL is required")
    engine = create_engine(args.database_url)
    try:
        report = backfill_index_inputs(sessionmaker(bind=engine, expire_on_commit=False), apply=args.apply)
        print(json.dumps(report, ensure_ascii=False, indent=2))
    finally:
        engine.dispose()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
