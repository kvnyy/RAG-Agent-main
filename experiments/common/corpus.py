"""Read only the files named in an explicit, versioned snapshot manifest."""

import json
import re
from dataclasses import dataclass
from hashlib import sha256
from pathlib import Path
from xml.etree import ElementTree as ET
from zipfile import ZipFile

from .evidence import Evidence, Role

MAX_FILE_BYTES = 16 * 1024 * 1024
HEADING = re.compile(r"^ {0,3}#{1,6}\s+(.+?)\s*$")
WORD = "{http://schemas.openxmlformats.org/wordprocessingml/2006/main}"


@dataclass(frozen=True, slots=True)
class Corpus:
    """一次固定快照实验所用的语料视图。

    `evidence` 保存通过清单校验、可用于检索和核验的非空证据块；
    `roles` 保存来源清单中声明的全部角色，即使某个来源最终没有产生文本块。
    快照名称由数据集和单条 Evidence 保存，Corpus 本身只保留聚合所需的数据。
    """

    evidence: tuple[Evidence, ...]
    roles: frozenset[Role]


def _windows(start, end, size=36, overlap=8):
    """把闭区间 `[start, end]` 切成连续窗口，并让相邻窗口部分重叠。

    参数：
        start: 区间起始坐标，采用从 1 开始的行号或段落号。
        end: 区间结束坐标，且包含该坐标。
        size: 每个窗口最多包含的坐标数量。
        overlap: 相邻窗口重复覆盖的坐标数量。

    产出：
        按顺序产出每个窗口的 `(起始坐标, 结束坐标)`，两端均包含。
        若 `start > end`，则不产出任何窗口。
    """
    while start <= end:
        last = min(end, start + size - 1)
        yield start, last
        if last == end:
            break
        start = last + 1 - overlap


def _code_regions(raw, lines):
    """为 C 文件计算适合切块的区域，并尽可能保留函数边界。

    安装了 tree-sitter 时，解析函数定义及其符号名；函数外的文件级内容
    单独标记为 `c_file_scope`。解析器不可用或源码有语法错误时，返回覆盖
    全文件的回退区域，后续仍由 `_windows` 按行切分，保证证据坐标完整。

    参数：
        raw: 已规范化换行符的 C 源码 UTF-8 字节。
        lines: 与 `raw` 对应的源码行列表，用于确定文件范围。

    返回：
        `(起始行, 结束行, 符号名, 区域类型)` 元组列表；行号从 1 开始，
        结束行包含在区域内。
    """
    try:
        import tree_sitter_c
        from tree_sitter import Language, Parser
    except ImportError:
        return [(1, len(lines), "", "c_line_windows")]
    tree = Parser(Language(tree_sitter_c.language())).parse(raw)
    if tree.root_node.has_error:
        return [(1, len(lines), "", "c_parse_fallback")]
    functions = []
    pending = [tree.root_node]
    while pending:
        node = pending.pop()
        if node.type != "function_definition":
            pending.extend(reversed(node.named_children))
            continue
        declarator = node.child_by_field_name("declarator")
        while declarator is not None and declarator.type != "identifier":
            nested = declarator.child_by_field_name("declarator")
            if nested is None and declarator.type == "parenthesized_declarator" and declarator.named_children:
                nested = declarator.named_children[0]
            declarator = nested
        symbol = declarator.text.decode("utf-8") if declarator is not None else ""
        end = node.end_point.row + bool(node.end_point.column)
        functions.append((node.start_point.row + 1, end, symbol))
    regions = []
    lo = 1
    for start, end, symbol in sorted(functions):
        if lo < start:
            regions.append((lo, start - 1, "", "c_file_scope"))
        if end >= lo:
            regions.append((max(lo, start), end, symbol, "c_function"))
            lo = end + 1
    if lo <= len(lines):
        regions.append((lo, len(lines), "", "c_file_scope"))
    return regions


def _markdown_regions(lines):
    """按 Markdown 一级至六级标题划分文档区域。

    每个标题所在行作为对应章节的起始行，区域结束于下一个标题前一行。
    若文档开头在首个标题之前已有内容，会插入一个无标题区域；没有任何
    标题时则将整份文档视为一个无标题区域。返回坐标均为从 1 开始的闭区间。
    """
    sections = [(i, m[1]) for i, line in enumerate(lines, 1) if (m := HEADING.match(line))]
    if not sections or sections[0][0] != 1:
        sections.insert(0, (1, ""))
    return [(start, next_start - 1, label, "markdown_section")
            for (start, label), (next_start, _) in zip(sections, sections[1:] + [(len(lines) + 1, "")], strict=True)]


def _paragraphs(raw):
    """从 DOCX 压缩包的主文档 XML 中提取段落文本。

    只读取 `word/document.xml`，并限制解压后的 XML 大小；遇到 DTD 或实体
    声明时直接拒绝，避免解析外部实体。每个返回字符串对应一个 Word 段落，
    段落内的文本节点按文档顺序拼接。

    参数：
        raw: DOCX 文件的原始字节内容。

    返回：
        按文档顺序排列的段落文本列表。

    异常：
        XML 缺失、超过大小限制、含 DTD/实体声明或格式无效时抛出异常。
    """
    from io import BytesIO

    with ZipFile(BytesIO(raw)) as doc:
        info = doc.getinfo("word/document.xml")
        if info.file_size > MAX_FILE_BYTES:
            raise ValueError("DOCX document XML exceeds size limit")
        xml = doc.read(info)
    if b"<!DOCTYPE" in xml or b"<!ENTITY" in xml:
        raise ValueError("DTD is not supported in DOCX")
    document = ET.fromstring(xml)
    return ["".join(t.text or "" for t in p.iter(WORD + "t")) for p in document.iter(WORD + "p")]


def _sources(root, source, snapshot):
    """验证一个来源文件，并按其格式产生带来源坐标的 Evidence。

    在打开文件前检查路径是规范的相对路径，解析后确认它仍位于语料根目录
    且不是符号链接；读取时限制文件大小，并将内容哈希与 manifest 对比。
    通过校验后，根据 C、Markdown、普通文本或 DOCX 格式识别区域，再按窗口
    切块；空白块会被丢弃。此函数只处理清单明确列出的单个来源。

    参数：
        root: 已解析的快照根目录。
        source: manifest 中的一条来源记录，至少包含路径、格式、角色、版本和哈希。
        snapshot: 当前固定快照名称，写入每条生成的 Evidence。

    产出：
        该来源中的非空 Evidence 块；没有可用内容时不产出记录。

    异常：
        路径不安全、文件不存在或越界、文件太大、哈希不匹配、格式与角色
        不一致或格式不支持时抛出异常。
    """
    path = source["path"]
    if not path or "\\" in path or ":" in path or any(p in {"", ".", ".."} for p in path.split("/")):
        raise ValueError("Expected a canonical relative allowlisted path")
    target = root / path
    resolved = target.resolve(strict=True)
    if not resolved.is_relative_to(root) or not resolved.is_file() or resolved != target:
        raise ValueError("Allowlisted file must resolve inside the snapshot without links")
    with resolved.open("rb") as stream:
        raw = stream.read(MAX_FILE_BYTES + 1)
    if len(raw) > MAX_FILE_BYTES or sha256(raw).hexdigest() != source["sha256"]:
        raise ValueError(f"File too large or checksum mismatch: {source['id']}")
    fmt = source["format"]
    role = Role(source["role"])
    if (fmt == "c") != (role == Role.CODE):
        raise ValueError("Only C source/header entries may use code role or C format")
    if fmt == "docx":
        lines = _paragraphs(raw)
        regions = [(1, len(lines), "", "docx_paragraphs")]
        unit = "paragraph"
    elif fmt in {"c", "markdown", "text"}:
        text = raw.decode(source.get("encoding", "utf-8-sig")).replace("\r\n", "\n").replace("\r", "\n")
        lines = text.split("\n")
        if lines[-1] == "":
            lines.pop()
        unit = "line"
        if fmt == "c":
            regions = _code_regions(text.encode(), lines)
        elif fmt == "markdown":
            regions = _markdown_regions(lines)
        else:
            regions = [(1, len(lines), "", "text_lines")]
    else:
        raise ValueError("Unsupported snapshot format")
    size = 10 if unit == "paragraph" else 36
    conditions = tuple(source.get("conditions", ()))
    for first, last, label, kind in regions:
        for start, end in _windows(first, last, size, min(8, size // 3)):
            text = "\n".join(lines[start - 1:end])
            if text.strip():
                yield Evidence(snapshot, source["id"], path, role, source["revision"], source.get("release"),
                               unit, start, end, text, symbol=label if fmt == "c" else "",
                               section=label if fmt == "markdown" else "", conditions=conditions, locator_kind=kind)


def corpus_from_entries(root: Path, snapshot: str, files: list[dict]) -> Corpus:
    """从已解析的来源清单装配 Corpus，并在构建时执行去重和内容校验。

    来源 ID 和规范化路径都必须唯一；每条来源先计入角色集合，再交给
    `_sources` 做路径、大小和 SHA-256 校验并生成证据块。保留清单声明的
    角色而不是从 Evidence 反推，确保没有产生文本块的来源也不会丢失其角色。
    最终 Corpus 只包含不可变的 Evidence 元组和 Role 集合，不重复保存快照
    名称或 manifest 哈希。

    参数：
        root: 快照文件所在根目录；必须存在且可解析。
        snapshot: 当前快照标识，会写入每个 Evidence。
        files: manifest 中已完成基本结构检查的来源记录列表。

    返回：
        至少含一个可用证据块的 Corpus。

    异常：
        来源 ID 或路径重复、来源文件校验失败，或所有来源都没有可用内容时抛出异常。
    """
    root = root.resolve(strict=True)
    evidence, ids, paths, roles = [], set(), set(), set()
    for source in files:
        if source["id"] in ids or source["path"].casefold() in paths:
            raise ValueError("Duplicate source ID or path")
        ids.add(source["id"])
        paths.add(source["path"].casefold())
        roles.add(Role(source["role"]))
        evidence.extend(_sources(root, source, snapshot))
    if not evidence:
        raise ValueError("No usable chunks in snapshot")
    return Corpus(tuple(evidence), frozenset(roles))


def load_corpus(root: Path, manifest: Path) -> Corpus:
    """读取并校验 manifest，再装载其中显式列出的固定快照文件。

    本函数先验证快照标识、文件列表及每条来源的必填字段和可选条件，之后
    委托 `corpus_from_entries` 完成路径、哈希、格式和证据块校验。实际读取
    范围严格限制在 manifest 的 `files` 列表内；不会扫描快照目录来发现额外文件。

    参数：
        root: 快照根目录。
        manifest: 描述快照名称和 allowlist 文件列表的 JSON manifest 路径。

    返回：
        由清单文件构成的 Corpus；Corpus 仅含 Evidence 与 Role 集合。

    异常：
        manifest 无法读取或解析、字段缺失/格式不正确、清单为空，或来源文件
        未通过 `corpus_from_entries` 校验时抛出异常。
    """
    root = root.resolve(strict=True)
    raw = manifest.read_bytes()
    data = json.loads(raw)
    snapshot = data["snapshot"]
    if not isinstance(snapshot, str) or not snapshot.strip() or not isinstance(data["files"], list) or not data["files"]:
        raise ValueError("Invalid or empty snapshot manifest")
    for source in data["files"]:
        if not all(isinstance(source.get(key), str) and source[key].strip() for key in
                   ("id", "path", "role", "format", "revision", "sha256")):
            raise ValueError("Incomplete source manifest entry")
        release = source.get("release")
        conditions = source.get("conditions", [])
        if (release is not None and (not isinstance(release, str) or not release.strip())
                or not isinstance(conditions, list) or not all(isinstance(c, str) and c.strip() for c in conditions)):
            raise ValueError("Invalid release or conditions")
    return corpus_from_entries(root, snapshot, data["files"])
