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
    snapshot: str
    evidence: tuple[Evidence, ...]
    roles: frozenset[Role]
    manifest_sha256: str


def _windows(start, end, size=36, overlap=8):
    while start <= end:
        last = min(end, start + size - 1)
        yield start, last
        if last == end:
            break
        start = last + 1 - overlap


def _code_regions(raw, lines):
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
    sections = [(i, m[1]) for i, line in enumerate(lines, 1) if (m := HEADING.match(line))]
    if not sections or sections[0][0] != 1:
        sections.insert(0, (1, ""))
    return [(start, next_start - 1, label, "markdown_section")
            for (start, label), (next_start, _) in zip(sections, sections[1:] + [(len(lines) + 1, "")], strict=True)]


def _paragraphs(raw):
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
    return Corpus(snapshot, tuple(evidence), frozenset(roles), sha256(json.dumps(files, sort_keys=True).encode()).hexdigest())


def load_corpus(root: Path, manifest: Path) -> Corpus:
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
