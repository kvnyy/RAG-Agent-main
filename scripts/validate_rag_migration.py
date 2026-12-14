from __future__ import annotations

import argparse
import json
import os
import sqlite3
import subprocess
import sys
import tempfile
import threading
from datetime import datetime, timezone
from pathlib import Path
from urllib.parse import unquote, urlparse

from sqlalchemy import create_engine, func, select
from sqlalchemy.exc import IntegrityError
from sqlalchemy.orm import sessionmaker

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from backend.app.infrastructure.database import (  # noqa: E402
    ChunkModel,
    IndexVersionModel,
    KnowledgeBaseModel,
)


def _command(args: list[str], database_url: str) -> dict:
    environment = {**os.environ, "DATABASE_URL": database_url}
    completed = subprocess.run(
        args, cwd=ROOT, env=environment, text=True, capture_output=True, check=False,
    )
    return {
        "command": args,
        "returncode": completed.returncode,
        "stdout": completed.stdout[-12000:],
        "stderr": completed.stderr[-12000:],
    }


def _sqlite_path(database_url: str) -> Path:
    parsed = urlparse(database_url)
    if parsed.scheme != "sqlite" or not parsed.path:
        raise ValueError("An absolute sqlite:/// URL is required")
    raw_path = unquote(parsed.path)
    if os.name == "nt" and len(raw_path) >= 3 and raw_path[0] == "/" and raw_path[2] == ":":
        raw_path = raw_path[1:]
    path = Path(raw_path)
    if not path.is_absolute():
        path = (ROOT / path).resolve()
    return path


def _copy_sqlite(source_url: str, target: Path) -> str:
    source = _sqlite_path(source_url)
    if not source.is_file():
        raise ValueError(f"SQLite source does not exist: {source}")
    target = target.resolve()
    if source.resolve() == target:
        raise ValueError("Validation must use a copy, never the source database")
    if target.exists():
        raise ValueError(f"Refusing to overwrite validation copy: {target}")
    target.parent.mkdir(parents=True, exist_ok=True)
    source_db = sqlite3.connect(source)
    target_db = sqlite3.connect(target)
    try:
        source_db.backup(target_db)
    finally:
        target_db.close()
        source_db.close()
    return f"sqlite:///{target.as_posix()}"


def _concurrent_activation_guard(database_url: str) -> dict:
    engine = create_engine(database_url)
    sessions = sessionmaker(bind=engine, expire_on_commit=False)
    suffix = datetime.now(timezone.utc).strftime("%H%M%S%f")
    kb_id = f"migration-check-{suffix}"
    ids = [f"migration-check-a-{suffix}", f"migration-check-b-{suffix}"]
    outcomes: list[str] = []
    lock = threading.Lock()
    try:
        with sessions() as session:
            session.add(KnowledgeBaseModel(id=kb_id, workspace_id="migration-check", name=kb_id))
            for index_id in ids:
                session.add(IndexVersionModel(
                    id=index_id, workspace_id="migration-check", kb_id=kb_id,
                    status="ready", profile_id="migration-check", profile_snapshot={}, manifest_json={},
                ))
            session.commit()

        def activate(index_id: str) -> None:
            try:
                with sessions() as session:
                    row = session.get(IndexVersionModel, index_id)
                    row.status = "active"
                    session.commit()
                result = "activated"
            except IntegrityError:
                result = "rejected_by_unique_guard"
            with lock:
                outcomes.append(result)

        threads = [threading.Thread(target=activate, args=(index_id,)) for index_id in ids]
        for thread in threads:
            thread.start()
        for thread in threads:
            thread.join()
        with sessions() as session:
            active = session.scalar(select(func.count()).select_from(IndexVersionModel).where(
                IndexVersionModel.kb_id == kb_id, IndexVersionModel.status == "active",
            ))
        passed = active == 1 and outcomes.count("activated") == 1
        return {"passed": passed, "active_count": active, "outcomes": sorted(outcomes)}
    finally:
        with sessions() as session:
            for index_id in ids:
                row = session.get(IndexVersionModel, index_id)
                if row is not None:
                    session.delete(row)
            kb = session.get(KnowledgeBaseModel, kb_id)
            if kb is not None:
                session.delete(kb)
            session.commit()
        engine.dispose()


def validate(database_url: str, *, run_contract_tests: bool = False) -> dict:
    report = {
        "schema_version": "1.0",
        "database_kind": database_url.split(":", 1)[0],
        "started_at": datetime.now(timezone.utc).isoformat(),
        "commands": [],
        "warnings": [],
    }
    for args in [
        [sys.executable, "-m", "alembic", "-c", "backend/alembic.ini", "upgrade", "head"],
        [sys.executable, "-m", "alembic", "-c", "backend/alembic.ini", "current"],
        [sys.executable, "scripts/migrate_rag_index_inputs.py", "--database-url", database_url, "--apply"],
    ]:
        result = _command(args, database_url)
        report["commands"].append(result)
        if result["returncode"]:
            raise RuntimeError(f"Migration validation command failed: {args}; {result['stderr']}")
    engine = create_engine(database_url)
    try:
        with engine.connect() as connection:
            owned = connection.scalar(select(func.count()).select_from(ChunkModel).where(
                ChunkModel.index_version_id.is_not(None)
            ))
    finally:
        engine.dispose()
    if owned:
        report["warnings"].append(
            f"Downgrade not run: {owned} index-owned Chunks require the Phase B Contract migration."
        )
    else:
        for revision in ["20261201_0003", "head"]:
            result = _command(
                [sys.executable, "-m", "alembic", "-c", "backend/alembic.ini", "upgrade", revision],
                database_url,
            )
            report["commands"].append(result)
            if result["returncode"]:
                raise RuntimeError(f"Rollback/forward validation failed at {revision}: {result['stderr']}")
    report["concurrent_activation"] = _concurrent_activation_guard(database_url)
    if not report["concurrent_activation"]["passed"]:
        raise RuntimeError("Concurrent activation guard failed")
    if run_contract_tests:
        result = _command(
            [sys.executable, "-m", "pytest", "tests/platform/contract/test_rolling_compatibility.py", "-q"],
            database_url,
        )
        report["commands"].append(result)
        if result["returncode"]:
            raise RuntimeError(f"Compatibility chat tests failed: {result['stderr']}")
    else:
        report["warnings"].append("Compatibility chat tests not requested; use --run-contract-tests.")
    report["status"] = "passed"
    return report


def main() -> int:
    parser = argparse.ArgumentParser(description="Validate migrations on an explicitly isolated database copy.")
    parser.add_argument("--database-url", default=os.getenv("DATABASE_URL", ""))
    parser.add_argument("--sqlite-source-url", help="Source is copied with SQLite backup; never modified.")
    parser.add_argument("--copy-to", type=Path)
    parser.add_argument("--run-contract-tests", action="store_true")
    parser.add_argument("--confirm-isolated-copy", action="store_true")
    parser.add_argument("--out", type=Path)
    args = parser.parse_args()
    if not args.confirm_isolated_copy:
        parser.error("--confirm-isolated-copy is required")
    temporary = None
    if args.sqlite_source_url:
        if args.copy_to:
            target = args.copy_to
        else:
            temporary = tempfile.TemporaryDirectory(prefix="rag-migration-validation-")
            target = Path(temporary.name) / "copy.db"
        database_url = _copy_sqlite(args.sqlite_source_url, target)
    else:
        database_url = args.database_url
    if not database_url:
        parser.error("Provide --database-url for an isolated copy or --sqlite-source-url")
    if args.sqlite_source_url and args.database_url:
        parser.error("Use either --database-url or --sqlite-source-url, not both")
    try:
        report = validate(database_url, run_contract_tests=args.run_contract_tests)
    finally:
        if temporary is not None:
            temporary.cleanup()
    rendered = json.dumps(report, ensure_ascii=False, indent=2) + "\n"
    if args.out:
        args.out.parent.mkdir(parents=True, exist_ok=True)
        args.out.write_text(rendered, encoding="utf-8")
    print(rendered, end="")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
