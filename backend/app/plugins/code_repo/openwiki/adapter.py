"""OpenWiki 真实产物适配器（按 0.9.x 实际落盘 schema 实现）。

实测核实（langchain-ai/openwiki，Node CLI，产物写在仓库内 ``openwiki/``）：
- ``openwiki/.page-manifest.json``：schemaVersion=1，pages 以
  ``/openwiki/<path>.md`` 为键，记录 pageVersion、completedBy、gitHead（固定提交）、
  sourceFingerprint；同一次生成的 gitHead 单一，可与接入时冻结的提交哈希核对。
- ``openwiki/<分类>/<页>.md``：带 YAML front matter（含 sources: repo://...）的页面。
- ``openwiki/.claims/<同路径>.json``：与内容页镜像的 Grounded Claims sidecar，
  schemaVersion=1，claims[].statement 为原子事实，claims[].evidence[].resource
  为 ``repo://<相对路径>[#L<起>-L<止>]`` 形式的版本化源码证据（version 为不透明令牌）。
  index.md / INSTRUCTIONS.md 等导航页没有 sidecar，属正常现象。

本适配器是模型无关、纯文件的离线读取，与 OpenWiki 官方 MCP 工具
openwiki_search/openwiki_read 读取同一份落盘 wiki，但不依赖 Node 进程或 MCP 会话。
找不到 sidecar 时退回 Markdown 容错解析（见 _fallback_markdown_units），
整个 openwiki/ 目录缺失时返回不可用，由上层走源码+文档两源知识库。
"""

from __future__ import annotations

import json
import logging
import os
import re
from dataclasses import dataclass

from ..evidence import CodeEvidenceUnit, CodeLocator, SourceType, UnitStatus
from ..parsers.markdown_section import split_markdown

logger = logging.getLogger(__name__)

_REPO_RESOURCE_PATTERN = re.compile(
    r"^repo://(?P<path>[\w./\-]+\.[A-Za-z0-9]+)(?:#L(?P<start>\d+)(?:-L?(?P<end>\d+))?)?$"
)
_MARKDOWN_BACKLINK_PATTERN = re.compile(
    r"([\w./\-]+\.[A-Za-z0-9]+)(?:#L(?P<start>\d+)(?:-L?(?P<end>\d+))?)?"
)
_WIKI_EXTENSIONS = (".md", ".markdown")
_MANIFEST_NAME = ".page-manifest.json"
_CLAIMS_DIR = ".claims"


@dataclass(slots=True)
class OpenWikiStatus:
    available: bool
    wiki_root: str
    page_count: int
    reason: str = ""
    git_head: str = ""
    sidecar_count: int = 0


def parse_repo_resource(resource: str) -> dict:
    """解析 repo:// 证据 URI 为定位坐标；无法识别时返回空字典。"""
    match = _REPO_RESOURCE_PATTERN.match(resource.strip())
    if not match:
        return {}
    result = {"path": match.group("path")}
    if match.group("start"):
        result["line_start"] = int(match.group("start"))
        result["line_end"] = int(match.group("end") or match.group("start"))
    return result


class OpenWikiAdapter:
    """读取本地 OpenWiki 产物目录（即仓库内的 ``openwiki/``）。"""

    def __init__(self, wiki_root: str) -> None:
        self.wiki_root = wiki_root

    def probe(self) -> OpenWikiStatus:
        if not self.wiki_root or not os.path.isdir(self.wiki_root):
            return OpenWikiStatus(False, self.wiki_root, 0, "wiki 目录不存在（OpenWiki 尚未生成或路径错误）")
        pages = list(self._iter_markdown_pages())
        if not pages:
            return OpenWikiStatus(False, self.wiki_root, 0, "wiki 目录下没有 Markdown 页面")
        manifest = self._read_manifest()
        sidecar_count = sum(1 for _ in self._iter_sidecars())
        return OpenWikiStatus(
            True,
            self.wiki_root,
            len(pages),
            git_head=manifest.get("git_head", ""),
            sidecar_count=sidecar_count,
        )

    def load_wiki_units(self, *, repo: str, commit_hash: str) -> list[CodeEvidenceUnit]:
        status = self.probe()
        if not status.available:
            logger.warning("OpenWiki 不可用，退回两源知识库：%s", status.reason)
            return []

        units: list[CodeEvidenceUnit] = []
        for page_path in self._iter_markdown_pages():
            relative = os.path.relpath(page_path, self.wiki_root).replace(os.sep, "/")
            with open(page_path, encoding="utf-8", errors="replace") as handle:
                text = handle.read()
            if status.sidecar_count > 0:
                # 真实 OpenWiki 产物：页面章节 + Grounded Claims 事实单元。
                units.extend(self._page_section_units(text, relative, repo, commit_hash))
                units.extend(self._claim_units(relative, repo, commit_hash))
            else:
                # 无 Claims 的异类/旧版产物：退回 Markdown 源码回链容错解析。
                units.extend(self._fallback_markdown_units(text, relative, repo, commit_hash))
        logger.info(
            "OpenWiki 载入 %d 个证据单元（%d 页，%d sidecar，gitHead=%s）",
            len(units),
            status.page_count,
            status.sidecar_count,
            status.git_head[:10] or "未知",
        )
        return units

    # ---- 真实 schema：Grounded Claims sidecar --------------------------------

    def _claim_units(self, page_relative: str, repo: str, commit_hash: str) -> list[CodeEvidenceUnit]:
        sidecar = self._sidecar_path(page_relative)
        if not os.path.isfile(sidecar):
            return []  # 导航页无 sidecar，属正常。
        with open(sidecar, encoding="utf-8") as handle:
            data = json.load(handle)
        verified = bool(data.get("verification") and data.get("claims"))
        status = UnitStatus.VERIFIED if verified else UnitStatus.PENDING
        units: list[CodeEvidenceUnit] = []
        for claim in data.get("claims", []):
            resources = [
                coordinate
                for evidence in claim.get("evidence", [])
                if (coordinate := parse_repo_resource(evidence.get("resource", "")))
            ]
            primary = resources[0] if resources else {}
            locator = CodeLocator(
                repo=repo,
                commit_hash=commit_hash,
                wiki_page=page_relative,
                section="",
                path=primary.get("path", ""),
                line_start=primary.get("line_start"),
                line_end=primary.get("line_end"),
            )
            units.append(
                CodeEvidenceUnit(
                    text=claim.get("statement", "").strip(),
                    source_type=SourceType.OPENWIKI_WIKI,
                    scope=repo,
                    version={"commit": commit_hash, "claim_id": claim.get("id", "")},
                    locator=locator,
                    status=status,
                    parent_headings=(page_relative,),
                    metadata={
                        "grounded": "true",
                        "evidence_resources": json.dumps(resources, ensure_ascii=False),
                        "claim_id": claim.get("id", ""),
                    },
                )
            )
        return units

    def _page_section_units(
        self, text: str, page_relative: str, repo: str, commit_hash: str
    ) -> list[CodeEvidenceUnit]:
        # front matter 不进入检索正文，避免把 YAML 噪声当事实。
        body = self._strip_front_matter(text)
        sections = split_markdown(body)
        return [
            CodeEvidenceUnit(
                text=section.body,
                source_type=SourceType.OPENWIKI_WIKI,
                scope=repo,
                version={"commit": commit_hash},
                locator=CodeLocator(
                    repo=repo,
                    commit_hash=commit_hash,
                    wiki_page=page_relative,
                    section=" / ".join(section.title_path),
                ),
                # 页面章节本身不带逐条 Claim 校验，默认待确认。
                status=UnitStatus.PENDING,
                parent_headings=section.title_path,
            )
            for section in sections
        ]

    # ---- 后备：无 sidecar 时的 Markdown 源码回链容错 ---------------------------

    def _fallback_markdown_units(
        self, text: str, page_relative: str, repo: str, commit_hash: str
    ) -> list[CodeEvidenceUnit]:
        units = []
        for section in split_markdown(self._strip_front_matter(text)):
            backlinks = self._extract_source_backlinks(section.body)
            units.append(
                CodeEvidenceUnit(
                    text=section.body,
                    source_type=SourceType.OPENWIKI_WIKI,
                    scope=repo,
                    version={"commit": commit_hash},
                    locator=CodeLocator(repo=repo, commit_hash=commit_hash, wiki_page=page_relative),
                    status=UnitStatus.VERIFIED if backlinks else UnitStatus.PENDING,
                    parent_headings=section.title_path,
                    metadata={"source_backlinks": ",".join(backlinks[:5])},
                )
            )
        return units

    # ---- 路径与清单辅助 --------------------------------------------------------

    def _read_manifest(self) -> dict:
        path = os.path.join(self.wiki_root, _MANIFEST_NAME)
        if not os.path.isfile(path):
            return {}
        with open(path, encoding="utf-8") as handle:
            raw = json.load(handle)
        pages = raw.get("pages", {})
        git_heads = {entry.get("gitHead") for entry in pages.values() if entry.get("gitHead")}
        return {
            "schema_version": raw.get("schemaVersion"),
            "git_head": next(iter(git_heads), "") if len(git_heads) == 1 else "",
            "page_entries": len(pages),
        }

    def _sidecar_path(self, page_relative: str) -> str:
        stem = page_relative.rsplit(".", 1)[0]
        return os.path.join(self.wiki_root, _CLAIMS_DIR, f"{stem}.json")

    def _iter_markdown_pages(self):
        for current, _dirs, files in os.walk(self.wiki_root):
            if _CLAIMS_DIR in current.replace(os.sep, "/").split("/"):
                continue
            for name in files:
                if name.endswith(_WIKI_EXTENSIONS):
                    yield os.path.join(current, name)

    def _iter_sidecars(self):
        claims_root = os.path.join(self.wiki_root, _CLAIMS_DIR)
        for current, _dirs, files in os.walk(claims_root):
            for name in files:
                if name.endswith(".json"):
                    yield os.path.join(current, name)

    @staticmethod
    def _strip_front_matter(text: str) -> str:
        if not text.startswith("---"):
            return text
        end = text.find("\n---", 3)
        return text[end + 4 :].lstrip() if end != -1 else text

    @staticmethod
    def _extract_source_backlinks(body: str) -> list[str]:
        seen: dict[str, None] = {}
        for match in _MARKDOWN_BACKLINK_PATTERN.finditer(body):
            seen.setdefault(match.group(0), None)
        return list(seen.keys())
