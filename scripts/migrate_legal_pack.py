from __future__ import annotations

import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

from backend.app.bootstrap.settings import Settings  # noqa: E402
from backend.app.domain.models import (  # noqa: E402
    DocumentStatus,
    JobStatus,
    Role,
    WorkspaceContext,
)
from backend.app.infrastructure.container import ApplicationContainer  # noqa: E402

SOURCE_GLOBS = [
    "data/documents/*.txt",
    "data/documents/*.pdf",
    "data/legal_corpus/01_laws/text/*.txt",
    "data/legal_corpus/02_contract_templates/text/*.txt",
]


def main() -> int:
    settings = Settings.from_env()
    settings.job_backend = "inline"
    container = ApplicationContainer(settings)
    context = WorkspaceContext(
        workspace_id=settings.dev_workspace_id,
        user_id="legal-pack-migrator",
        role=Role.WORKSPACE_ADMIN,
        display_name="领域包迁移任务",
    )
    kb = next(
        (
            item
            for item in container.knowledge.list(context, include_temporary=False)
            if item.name == "租房合同知识库"
        ),
        None,
    )
    if kb is None:
        kb = container.knowledge.create(
            context,
            "租房合同知识库",
            "由 legal_lease_risk 领域包迁移的法规、模板与回归样本",
        )

    files: list[Path] = []
    for pattern in SOURCE_GLOBS:
        files.extend(sorted(ROOT.glob(pattern)))
    unique_files = list(dict.fromkeys(files))
    imported = 0
    duplicates = 0
    failed: list[dict[str, str]] = []
    for path in unique_files:
        try:
            document, job, duplicate = container.knowledge.upload(
                context,
                kb.id,
                path.name,
                path.read_bytes(),
                "application/pdf" if path.suffix.lower() == ".pdf" else "text/plain",
            )
            if duplicate:
                duplicates += 1
                continue
            if job and job.status not in {JobStatus.SUCCEEDED, JobStatus.FAILED}:
                job = container.repository.get_ingestion_job(job.id, context.workspace_id)
            current = container.repository.get_document(document.id, context.workspace_id)
            if current is None or current.status != DocumentStatus.READY:
                failed.append(
                    {"file": str(path.relative_to(ROOT)), "error": current.error if current else "missing"}
                )
                continue
            imported += 1
        except Exception as exc:
            failed.append({"file": str(path.relative_to(ROOT)), "error": str(exc)})

    index = container.indexing.create_build(context, kb.id, auto_activate=True)
    index = container.repository.get_index_version(index.id, context.workspace_id)
    refreshed_kb = container.knowledge.get(context, kb.id)
    print(
        {
            "knowledge_base_id": refreshed_kb.id,
            "imported": imported,
            "duplicates": duplicates,
            "failed": failed,
            "index_id": refreshed_kb.active_index_version_id,
            "chunk_count": (index.manifest or {}).get("chunk_count", 0) if index else 0,
        }
    )
    container.close()
    return 0 if not failed and refreshed_kb.active_index_version_id else 1


if __name__ == "__main__":
    raise SystemExit(main())
