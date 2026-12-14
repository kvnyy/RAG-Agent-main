"""可溯源代码证据单元。

对应开题定稿形式化定义：e=(text, source_type, scope, version, locator, status)。
所有切片在切分阶段即固化版本与定位元数据，后续检索、重排、生成只透传、
不改写定位信息，以支撑文件行号级引用回链校验。
"""

from __future__ import annotations

import hashlib
from dataclasses import dataclass, field
from enum import StrEnum


class SourceType(StrEnum):
    """证据来源类型。"""

    SOURCE_CODE = "source_code"
    PROJECT_DOC = "project_doc"
    OPENWIKI_WIKI = "openwiki_wiki"


class UnitStatus(StrEnum):
    """证据状态：已核验 / 待确认 / 缺失 / 冲突。"""

    VERIFIED = "verified"
    PENDING = "pending"
    MISSING = "missing"
    CONFLICT = "conflict"


@dataclass(frozen=True, slots=True)
class CodeLocator:
    """证据定位元数据。

    源码证据填写 path/symbol/line_start/line_end；Wiki 与项目文档证据
    填写 wiki_page/section 或 doc_title/section。两类定位可同时存在
    （例如 Wiki 页面中带 Grounded Claim 的段落同时回链源码行号）。
    """

    repo: str
    commit_hash: str
    path: str = ""
    symbol: str = ""
    line_start: int | None = None
    line_end: int | None = None
    wiki_page: str = ""
    doc_title: str = ""
    section: str = ""

    def citation_string(self) -> str:
        """生成可点击的人类可读定位串，行号级证据精确到 #L 区间。"""
        head = f"{self.repo}@{self.commit_hash[:10]}"
        if self.path:
            location = self.path
            if self.line_start is not None and self.line_end is not None:
                location += f"#L{self.line_start}-L{self.line_end}"
            elif self.line_start is not None:
                location += f"#L{self.line_start}"
            if self.symbol:
                location += f" ({self.symbol})"
            return f"{head}:{location}"
        if self.wiki_page:
            return f"{head}:wiki/{self.wiki_page}" + (f"#{self.section}" if self.section else "")
        if self.doc_title:
            return f"{head}:doc/{self.doc_title}" + (f"#{self.section}" if self.section else "")
        return head


@dataclass(slots=True)
class CodeEvidenceUnit:
    """带状态的可溯源证据单元。

    unit_id 由定位坐标与内容哈希共同决定，同一提交内幂等：重复构建
    知识库不会产生重复 ID，便于 BM25 库与向量库对齐以及重复证据合并。
    """

    text: str
    source_type: SourceType
    scope: str
    version: dict[str, str]
    locator: CodeLocator
    status: UnitStatus = UnitStatus.PENDING
    parent_headings: tuple[str, ...] = ()
    metadata: dict[str, str] = field(default_factory=dict)
    unit_id: str = ""

    def __post_init__(self) -> None:
        if self.unit_id:
            return
        basis = "|".join(
            [
                self.locator.repo,
                self.locator.commit_hash,
                self.source_type.value,
                self.locator.path,
                self.locator.symbol,
                str(self.locator.line_start),
                str(self.locator.line_end),
                self.locator.wiki_page,
                self.locator.doc_title,
                self.locator.section,
                hashlib.sha1(self.text.encode("utf-8")).hexdigest()[:16],
            ]
        )
        self.unit_id = hashlib.sha1(basis.encode("utf-8")).hexdigest()[:16]

    def to_evidence_metadata(self) -> dict[str, str]:
        """映射到平台 Chunk/Evidence 的 metadata 字段（字符串化以兼容向量库过滤）。"""
        data = {
            "unit_id": self.unit_id,
            "source_type": self.source_type.value,
            "scope": self.scope,
            "status": self.status.value,
            "locator": self.locator.citation_string(),
            "commit_hash": self.locator.commit_hash,
            "path": self.locator.path,
            "symbol": self.locator.symbol,
        }
        if self.locator.line_start is not None:
            data["line_start"] = str(self.locator.line_start)
        if self.locator.line_end is not None:
            data["line_end"] = str(self.locator.line_end)
        if self.locator.wiki_page:
            data["wiki_page"] = self.locator.wiki_page
        if self.locator.section:
            data["section"] = self.locator.section
        data.update(self.metadata)
        return data
