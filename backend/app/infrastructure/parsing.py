from __future__ import annotations

import csv
import io
import re
import zipfile
from dataclasses import dataclass, field
from pathlib import Path
from typing import Any

from ..domain.documents import SUPPORTED_EXTENSIONS
from ..domain.errors import ValidationError

MAX_UNCOMPRESSED_BYTES = 500 * 1024 * 1024


@dataclass(slots=True)
class ParsedContent:
    text: str
    metadata: dict[str, Any] = field(default_factory=dict)


def _guard_zip_container(data: bytes, filename: str) -> None:
    if Path(filename).suffix.lower() not in {".docx", ".xlsx"}:
        return
    try:
        with zipfile.ZipFile(io.BytesIO(data)) as archive:
            total = sum(info.file_size for info in archive.infolist())
            if total > MAX_UNCOMPRESSED_BYTES:
                raise ValidationError("压缩文档解压后体积超过限制")
            for info in archive.infolist():
                if ".." in Path(info.filename).parts:
                    raise ValidationError("文档包含非法内部路径")
    except zipfile.BadZipFile as exc:
        raise ValidationError("文档不是有效的 Office 压缩容器") from exc


class DocumentParser:
    supported_extensions = SUPPORTED_EXTENSIONS

    def parse(self, filename: str, data: bytes) -> ParsedContent:
        suffix = Path(filename).suffix.lower()
        if suffix not in SUPPORTED_EXTENSIONS:
            raise ValidationError(f"不支持的文件格式: {suffix or 'unknown'}")
        if not data:
            raise ValidationError("文件内容为空")
        _guard_zip_container(data, filename)

        if suffix == ".pdf":
            return self._parse_pdf(data, filename)
        if suffix == ".docx":
            return self._parse_docx(data)
        if suffix in {".txt", ".md", ".markdown"}:
            return self._parse_text(data)
        if suffix in {".html", ".htm"}:
            return self._parse_html(data)
        if suffix == ".csv":
            return self._parse_csv(data)
        return self._parse_xlsx(data)

    @staticmethod
    def _decode_text(data: bytes) -> str:
        for encoding in ("utf-8-sig", "utf-8", "gb18030", "big5"):
            try:
                return data.decode(encoding)
            except UnicodeDecodeError:
                continue
        return data.decode("utf-8", errors="replace")

    def _parse_text(self, data: bytes) -> ParsedContent:
        text = self._decode_text(data)
        return ParsedContent(text=text, metadata={"parser": "text"})

    def _parse_pdf(self, data: bytes, filename: str) -> ParsedContent:
        pages: list[str] = []
        parser_name = ""
        try:
            import pdfplumber

            with pdfplumber.open(io.BytesIO(data)) as pdf:
                for page in pdf.pages:
                    text = page.extract_text() or ""
                    tables = page.extract_tables() or []
                    for table in tables:
                        rows = [" | ".join(str(cell or "") for cell in row) for row in table]
                        text += "\n" + "\n".join(rows)
                    pages.append(text)
            parser_name = "pdfplumber"
        except Exception:
            try:
                from pypdf import PdfReader

                reader = PdfReader(io.BytesIO(data))
                pages = [(page.extract_text() or "") for page in reader.pages]
                parser_name = "pypdf"
            except Exception as exc:
                raise ValidationError("PDF 解析失败，请确认文件未加密且格式完整") from exc

        text = "\n\n".join(f"--- 第 {index} 页 ---\n{page}" for index, page in enumerate(pages, 1))
        if len(text.strip()) < 50:
            ocr_text = self._try_ocr_pdf(data, filename)
            if ocr_text:
                return ParsedContent(
                    text=ocr_text,
                    metadata={"parser": "ocr", "page_count": len(pages)},
                )
        return ParsedContent(text=text, metadata={"parser": parser_name, "page_count": len(pages)})

    @staticmethod
    def _try_ocr_pdf(data: bytes, filename: str) -> str:
        try:
            from cnocr import CnOcr
            from pdf2image import convert_from_bytes
        except ImportError:
            return ""
        try:
            images = convert_from_bytes(data, dpi=200)
            ocr = CnOcr()
            pages: list[str] = []
            for index, image in enumerate(images, 1):
                lines = ocr.ocr(image) or []
                pages.append(
                    f"--- 第 {index} 页 ---\n" + "\n".join(str(line.get("text", "")) for line in lines)
                )
            return "\n\n".join(pages)
        except Exception:
            return ""

    def _parse_docx(self, data: bytes) -> ParsedContent:
        try:
            from docx import Document as DocxDocument
        except ImportError as exc:
            raise ValidationError("DOCX 解析组件未安装") from exc
        document = DocxDocument(io.BytesIO(data))
        blocks = [paragraph.text for paragraph in document.paragraphs if paragraph.text.strip()]
        for table in document.tables:
            for row in table.rows:
                blocks.append(" | ".join(cell.text.strip() for cell in row.cells))
        return ParsedContent(text="\n\n".join(blocks), metadata={"parser": "python-docx"})

    def _parse_html(self, data: bytes) -> ParsedContent:
        try:
            from bs4 import BeautifulSoup
        except ImportError as exc:
            raise ValidationError("HTML 解析组件未安装") from exc
        soup = BeautifulSoup(self._decode_text(data), "html.parser")
        for tag in soup(["script", "style", "noscript"]):
            tag.decompose()
        text = "\n".join(line.strip() for line in soup.get_text("\n").splitlines() if line.strip())
        return ParsedContent(text=text, metadata={"parser": "beautifulsoup"})

    def _parse_csv(self, data: bytes) -> ParsedContent:
        text = self._decode_text(data)
        reader = csv.reader(io.StringIO(text))
        rows = [" | ".join(cell.strip() for cell in row) for row in reader]
        return ParsedContent(text="\n".join(rows), metadata={"parser": "csv"})

    def _parse_xlsx(self, data: bytes) -> ParsedContent:
        try:
            from openpyxl import load_workbook
        except ImportError as exc:
            raise ValidationError("XLSX 解析组件未安装") from exc
        workbook = load_workbook(io.BytesIO(data), read_only=True, data_only=True)
        sections: list[str] = []
        for sheet in workbook.worksheets:
            sections.append(f"## {sheet.title}")
            for row in sheet.iter_rows(values_only=True):
                values = [str(cell) if cell is not None else "" for cell in row]
                if any(values):
                    sections.append(" | ".join(values))
        return ParsedContent(text="\n".join(sections), metadata={"parser": "openpyxl"})


HEADING_RE = re.compile(
    r"^\s*(?:第[一二三四五六七八九十百千万0-9]+[章节条款]|[一二三四五六七八九十百千万]+[、.．]|[0-9]+(?:\.[0-9]+){0,3}[、.．\s]|[#]{1,6}\s+)"
)


def chunk_text(
    text: str,
    max_chars: int = 800,
    overlap: int = 100,
) -> list[tuple[str, str, int | None]]:
    if not text.strip():
        return []
    paragraphs = [item.strip() for item in re.split(r"\n\s*\n", text) if item.strip()]
    chunks: list[tuple[str, str, int | None]] = []
    section = ""
    page: int | None = None
    buffer = ""

    def flush() -> None:
        nonlocal buffer
        if not buffer.strip():
            return
        current = buffer.strip()
        if len(current) <= max_chars:
            chunks.append((current, section, page))
        else:
            start = 0
            while start < len(current):
                end = min(len(current), start + max_chars)
                if end < len(current):
                    boundary = max(current.rfind("。", start, end), current.rfind("\n", start, end))
                    if boundary > start + max_chars // 2:
                        end = boundary + 1
                chunks.append((current[start:end].strip(), section, page))
                if end >= len(current):
                    break
                start = max(start + 1, end - overlap)
        buffer = ""

    for paragraph in paragraphs:
        page_marker = re.match(r"^--- 第 (\d+) 页 ---$", paragraph)
        if page_marker:
            flush()
            page = int(page_marker.group(1))
            continue
        first_line = paragraph.splitlines()[0]
        if HEADING_RE.match(first_line):
            flush()
            section = first_line.strip("# ").strip()
        candidate = f"{buffer}\n\n{paragraph}".strip() if buffer else paragraph
        if len(candidate) > max_chars:
            flush()
        buffer = f"{buffer}\n\n{paragraph}".strip() if buffer else paragraph
    flush()
    return chunks

class DocumentParserAdapter:
    """Adapt the legacy format parser to the framework-independent Parser port."""

    def __init__(self, parser: DocumentParser | None = None):
        self.parser = parser or DocumentParser()

    def parse(self, document):
        from ..domain.errors import ValidationError
        from ..rag.contracts.base import ContractError, stable_hash
        from ..rag.contracts.documents import DocumentBlock, ParsedDocument

        if not document.data:
            raise ContractError("Document content is empty", code="empty_document")
        suffix = Path(document.filename).suffix.lower()
        if suffix not in SUPPORTED_EXTENSIONS:
            raise ContractError(f"Unsupported document format: {suffix or 'unknown'}", code="unsupported_format")
        try:
            parsed = self.parser.parse(document.filename, document.data)
        except ValidationError as exc:
            raise ContractError(str(exc), code="parser_failed") from exc
        if not parsed.text.strip():
            raise ContractError("Document parse result is empty", code="empty_parse")
        page_matches = list(re.finditer(r"^--- 第 (\d+) 页 ---$", parsed.text, re.MULTILINE))
        blocks = []
        if page_matches:
            for index, match in enumerate(page_matches):
                end = page_matches[index + 1].start() if index + 1 < len(page_matches) else len(parsed.text)
                text_value = parsed.text[match.end():end].strip()
                if text_value:
                    blocks.append(DocumentBlock(len(blocks), text_value, page=int(match.group(1))))
        else:
            sections = [item.strip() for item in re.split(r"\n{2,}", parsed.text) if item.strip()]
            blocks = [DocumentBlock(index, value, section=f"block-{index + 1}") for index, value in enumerate(sections)]
        if not blocks:
            blocks = [DocumentBlock(0, parsed.text.strip())]
        metadata = dict(parsed.metadata)
        metadata["raw_sha256"] = stable_hash(document.data.decode("utf-8", errors="replace"))
        return ParsedDocument(
            parser_name="legacy-document-parser",
            parser_version="1.0",
            blocks=tuple(blocks),
            metadata=metadata,
        )


class ObjectStoreReader:
    def __init__(self, storage):
        self.storage = storage

    def read(self, source):
        from ..rag.contracts.documents import RawDocument
        metadata = dict(source.metadata)
        data = self.storage.get(source.storage_key)
        return RawDocument(
            source=source,
            filename=str(metadata.get("filename") or Path(source.storage_key).name),
            mime_type=str(metadata.get("mime_type") or "application/octet-stream"),
            data=data,
            source_metadata=metadata,
        )
