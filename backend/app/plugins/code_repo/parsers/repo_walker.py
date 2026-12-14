"""固定提交仓库的遍历与知识库构建（两源退路：源码 + 原有文档）。

不依赖 git 可执行文件：提交哈希由调用方在接入时确定并传入，构建结果
记录仓库地址、提交、构建时间与解析器版本，形成可复现数据清单。
"""

from __future__ import annotations

import logging
import os
from dataclasses import dataclass, field
from datetime import datetime, timezone

from ..evidence import CodeEvidenceUnit, SourceType
from .markdown_section import split_markdown
from .python_source import _CODE_EXTENSIONS, _DOC_EXTENSIONS, _SKIP_DIRS, parse_python_file

logger = logging.getLogger(__name__)


@dataclass(slots=True)
class RepoManifest:
    repo: str
    commit_hash: str
    built_at: str
    parser_version: str
    unit_counts: dict[str, int] = field(default_factory=dict)
    skipped_files: list[str] = field(default_factory=list)

    def to_dict(self) -> dict:
        return {
            "repo": self.repo,
            "commit_hash": self.commit_hash,
            "built_at": self.built_at,
            "parser_version": self.parser_version,
            "unit_counts": self.unit_counts,
            "skipped_files": self.skipped_files,
        }


def build_repo_knowledge_base(
    repo_root: str,
    *,
    repo: str,
    commit_hash: str,
    parser_version: str = "code_repo-0.1.0",
    extra_doc_dirs: tuple[str, ...] = ("docs", "doc"),
) -> tuple[list[CodeEvidenceUnit], RepoManifest]:
    """遍历本地固定提交仓库，产出证据单元与构建清单。"""
    units: list[CodeEvidenceUnit] = []
    skipped: list[str] = []
    counts = {SourceType.SOURCE_CODE.value: 0, SourceType.PROJECT_DOC.value: 0}

    for current_root, dirnames, filenames in os.walk(repo_root):
        dirnames[:] = [name for name in dirnames if name not in _SKIP_DIRS and not name.startswith(".")]
        for filename in filenames:
            absolute = os.path.join(current_root, filename)
            relative = os.path.relpath(absolute, repo_root).replace(os.sep, "/")
            try:
                with open(absolute, encoding="utf-8", errors="strict") as handle:
                    text = handle.read()
            except (UnicodeDecodeError, OSError):
                skipped.append(relative)
                continue

            if filename.endswith(_CODE_EXTENSIONS):
                parsed = parse_python_file(
                    text,
                    repo=repo,
                    commit_hash=commit_hash,
                    relative_path=relative,
                    scope=repo,
                )
                units.extend(parsed)
                counts[SourceType.SOURCE_CODE.value] += len(parsed)
            elif filename.endswith(_DOC_EXTENSIONS) or _under_doc_dirs(relative, extra_doc_dirs):
                units.extend(
                    _doc_units(text, relative, repo, commit_hash, counts),
                )
            else:
                skipped.append(relative)

    manifest = RepoManifest(
        repo=repo,
        commit_hash=commit_hash,
        built_at=datetime.now(timezone.utc).isoformat(),
        parser_version=parser_version,
        unit_counts=counts,
        skipped_files=skipped,
    )
    logger.info("仓库 %s@%s 构建完成：%s", repo, commit_hash[:10], counts)
    return units, manifest


def _doc_units(
    text: str,
    relative: str,
    repo: str,
    commit_hash: str,
    counts: dict[str, int],
) -> list[CodeEvidenceUnit]:
    from ..evidence import CodeLocator, UnitStatus

    result: list[CodeEvidenceUnit] = []
    for section in split_markdown(text):
        result.append(
            CodeEvidenceUnit(
                text=section.body,
                source_type=SourceType.PROJECT_DOC,
                scope=repo,
                version={"commit": commit_hash},
                locator=CodeLocator(
                    repo=repo,
                    commit_hash=commit_hash,
                    doc_title=relative,
                    section=" / ".join(section.title_path),
                ),
                status=UnitStatus.PENDING,
                parent_headings=section.title_path,
            )
        )
    counts[SourceType.PROJECT_DOC.value] += len(result)
    return result


def _under_doc_dirs(relative: str, extra_doc_dirs: tuple[str, ...]) -> bool:
    head = relative.split("/", 1)[0]
    return head in extra_doc_dirs and relative.lower().endswith((".md", ".markdown", ".rst", ".txt"))
