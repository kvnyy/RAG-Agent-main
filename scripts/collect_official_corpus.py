#!/usr/bin/env python3
"""Collect official housing-rental laws and contract templates.

The collector intentionally uses only public government sources. It records the
canonical page, fetch time and SHA-256 for every downloaded artifact so that a
corpus snapshot can be audited or refreshed deterministically.
"""

from __future__ import annotations

import argparse
import hashlib
import html
import json
import re
from datetime import datetime, timezone
from pathlib import Path
from typing import Any
from urllib.parse import quote

import requests

try:
    from docx import Document
except ImportError as exc:
    raise SystemExit("缺少 python-docx，请先执行 pip install python-docx") from exc

try:
    from pypdf import PdfReader
except ImportError:
    PdfReader = None


ROOT = Path(__file__).resolve().parents[1]
CORPUS_ROOT = ROOT / "data" / "legal_corpus"
REGISTRY_PATH = CORPUS_ROOT / "06_manifests" / "sources.json"
USER_AGENT = (
    "Mozilla/5.0 (Windows NT 10.0; Win64; x64) "
    "AppleWebKit/537.36 (KHTML, like Gecko) "
    "Chrome/124.0.0.0 Safari/537.36"
)
FLK_BASE = "https://flk.npc.gov.cn"
FLK_DETAIL_API = f"{FLK_BASE}/law-search/search/flfgDetails"
FLK_DOWNLOAD_API = f"{FLK_BASE}/law-search/download/pc"
SESSION = requests.Session()
SESSION.headers.update(
    {
        "User-Agent": USER_AGENT,
        "Accept": "*/*",
        "Accept-Language": "zh-CN,zh;q=0.9,en;q=0.7",
    }
)


def now_iso() -> str:
    return datetime.now(timezone.utc).astimezone().isoformat(timespec="seconds")


def sha256_bytes(data: bytes) -> str:
    return hashlib.sha256(data).hexdigest()


def http_bytes(url: str, *, referer: str | None = None, timeout: int = 60) -> bytes:
    headers = {}
    if referer:
        headers["Referer"] = referer
    response = SESSION.get(url, headers=headers, timeout=timeout)
    response.raise_for_status()
    return response.content


def http_json(url: str, *, referer: str | None = None) -> dict[str, Any]:
    return json.loads(http_bytes(url, referer=referer).decode("utf-8"))


def extract_docx_text(path: Path) -> str:
    document = Document(path)
    lines = [paragraph.text.strip() for paragraph in document.paragraphs]
    for table in document.tables:
        for row in table.rows:
            cells = [cell.text.strip().replace("\n", " ") for cell in row.cells]
            if any(cells):
                lines.append(" | ".join(cells))
    return "\n".join(line for line in lines if line)


def extract_pdf_text(path: Path) -> str:
    if PdfReader is None:
        return ""
    reader = PdfReader(str(path))
    pages = [(page.extract_text() or "").strip() for page in reader.pages]
    return "\n\n".join(page for page in pages if page)


def strip_html(raw: str) -> str:
    raw = re.sub(r"<script\b[^>]*>.*?</script>", " ", raw, flags=re.I | re.S)
    raw = re.sub(r"<style\b[^>]*>.*?</style>", " ", raw, flags=re.I | re.S)
    raw = re.sub(r"<br\s*/?>", "\n", raw, flags=re.I)
    raw = re.sub(r"</(?:p|div|h[1-6]|li|tr)>", "\n", raw, flags=re.I)
    raw = re.sub(r"<[^>]+>", " ", raw)
    text = html.unescape(raw).replace("\xa0", " ").replace("\u3000", " ")
    lines = [re.sub(r"[ \t]+", " ", line).strip() for line in text.splitlines()]
    return "\n".join(line for line in lines if line)


def extract_article_from_html(raw: str, title: str) -> str:
    text = strip_html(raw)
    start = text.find(title)
    if start < 0:
        return text
    text = text[start:]
    end_markers = [
        "扫一扫在手机打开当前页",
        "【打印】",
        "【关闭】",
        "责任编辑：",
        "相关链接",
    ]
    ends = [text.find(marker, len(title)) for marker in end_markers]
    ends = [index for index in ends if index > 0]
    if ends:
        text = text[: min(ends)]
    return text.strip()


def canonical_flk_url(bbbs: str, title: str) -> str:
    return (
        f"{FLK_BASE}/detail?id={quote(bbbs)}"
        f"&fileId=&type=&title={quote(title)}"
    )


def collect_flk_law(item: dict[str, Any]) -> dict[str, Any]:
    bbbs = item["bbbs"]
    detail = http_json(f"{FLK_DETAIL_API}?bbbs={quote(bbbs)}", referer=FLK_BASE)
    data = detail.get("data") or {}
    if detail.get("code") != 200 or not data:
        raise RuntimeError(f"法规详情接口返回异常: {detail.get('msg')}")
    if data.get("sxx") != 3:
        raise RuntimeError(f"{item['title']} 当前状态码为 {data.get('sxx')}，不是有效版本")

    raw_dir = CORPUS_ROOT / "01_laws" / "raw"
    text_dir = CORPUS_ROOT / "01_laws" / "text"
    raw_dir.mkdir(parents=True, exist_ok=True)
    text_dir.mkdir(parents=True, exist_ok=True)

    download = http_json(
        f"{FLK_DOWNLOAD_API}?format=docx&bbbs={quote(bbbs)}&fileId=",
        referer=FLK_BASE,
    )
    download_url = (download.get("data") or {}).get("url")
    if not download_url:
        raise RuntimeError(f"无法取得 {item['title']} 的官方 DOCX 下载链接")
    raw_bytes = http_bytes(download_url, referer=FLK_BASE)
    if raw_bytes.startswith(b"PK\x03\x04"):
        suffix = ".docx"
    elif raw_bytes.startswith(b"\xd0\xcf\x11\xe0"):
        suffix = ".doc"
    else:
        suffix = Path(download_url.split("?", 1)[0]).suffix or ".bin"
    raw_path = raw_dir / f"{item['slug']}{suffix}"
    for stale_path in raw_dir.glob(f"{item['slug']}.*"):
        if stale_path != raw_path and stale_path.suffix.lower() in {".doc", ".docx"}:
            stale_path.unlink()
    raw_path.write_bytes(raw_bytes)
    if suffix == ".docx":
        text = extract_docx_text(raw_path)
        text_provenance = "国家法律法规数据库公开 DOCX"
    else:
        fallback_url = item.get("html_fallback_url")
        if not fallback_url:
            raise RuntimeError(
                f"{item['title']} 的官方附件是 {suffix}，当前环境无法直接转文本，"
                "且未配置 html_fallback_url"
            )
        fallback_bytes = http_bytes(fallback_url)
        fallback_html = fallback_bytes.decode("utf-8", errors="replace")
        text = extract_article_from_html(fallback_html, item["title"])
        text_provenance = f"官方网页正文：{fallback_url}"
    if len(text) < 100:
        raise RuntimeError(f"{item['title']} 提取文本过短，可能是文档编码或版式异常")
    text_path = text_dir / f"{item['slug']}.txt"
    text_path.write_text(text, encoding="utf-8")

    record = {
        "id": item["id"],
        "corpus_type": "law",
        "category": item["category"],
        "title": data.get("title") or item["title"],
        "jurisdiction": item["jurisdiction"],
        "authority": data.get("zdjgName") or item["authority"],
        "promulgated_date": data.get("gbrq") or item["promulgated_date"],
        "effective_date": data.get("sxrq") or item["effective_date"],
        "status": item["status"],
        "status_code": data.get("sxx"),
        "use": item["use"],
        "canonical_url": canonical_flk_url(bbbs, data.get("title") or item["title"]),
        "api_detail_url": f"{FLK_DETAIL_API}?bbbs={quote(bbbs)}",
        "raw_file": str(raw_path.relative_to(ROOT)).replace("\\", "/"),
        "text_file": str(text_path.relative_to(ROOT)).replace("\\", "/"),
        "char_count": len(text),
        "sha256": sha256_bytes(raw_bytes),
        "fetched_at": now_iso(),
        "raw_provenance": "国家法律法规数据库公开下载",
        "text_provenance": text_provenance,
    }
    return record


def collect_html_law(item: dict[str, Any]) -> dict[str, Any]:
    raw_bytes = http_bytes(item["url"])
    raw_dir = CORPUS_ROOT / "01_laws" / "raw"
    text_dir = CORPUS_ROOT / "01_laws" / "text"
    raw_dir.mkdir(parents=True, exist_ok=True)
    text_dir.mkdir(parents=True, exist_ok=True)
    raw_path = raw_dir / f"{item['slug']}.html"
    raw_path.write_bytes(raw_bytes)
    raw_html = raw_bytes.decode("utf-8", errors="replace")
    text = extract_article_from_html(raw_html, item["title"])
    if len(text) < 100:
        raise RuntimeError(f"{item['title']} 页面正文提取失败")
    text_path = text_dir / f"{item['slug']}.txt"
    text_path.write_text(text, encoding="utf-8")
    return {
        "id": item["id"],
        "corpus_type": "law",
        "category": item["category"],
        "title": item["title"],
        "jurisdiction": item["jurisdiction"],
        "authority": item["authority"],
        "promulgated_date": item["promulgated_date"],
        "effective_date": item["effective_date"],
        "status": item["status"],
        "status_code": None,
        "use": item["use"],
        "canonical_url": item["url"],
        "raw_file": str(raw_path.relative_to(ROOT)).replace("\\", "/"),
        "text_file": str(text_path.relative_to(ROOT)).replace("\\", "/"),
        "char_count": len(text),
        "sha256": sha256_bytes(raw_bytes),
        "fetched_at": now_iso(),
        "raw_provenance": "中国政府网公报公开页面",
        "text_provenance": "中国政府网公报公开页面",
    }


def collect_contract(item: dict[str, Any]) -> dict[str, Any]:
    raw_dir = CORPUS_ROOT / "02_contract_templates" / "raw"
    text_dir = CORPUS_ROOT / "02_contract_templates" / "text"
    raw_dir.mkdir(parents=True, exist_ok=True)
    text_dir.mkdir(parents=True, exist_ok=True)
    raw_bytes = http_bytes(item["download_url"], referer=item["url"])
    declared_path = Path(item["filename"])
    if raw_bytes.startswith(b"PK\x03\x04"):
        actual_suffix = ".docx"
    elif raw_bytes.startswith(b"\xd0\xcf\x11\xe0"):
        actual_suffix = ".doc"
    elif raw_bytes.startswith(b"%PDF"):
        actual_suffix = ".pdf"
    else:
        actual_suffix = declared_path.suffix
    raw_path = raw_dir / f"{declared_path.stem}{actual_suffix}"
    raw_path.write_bytes(raw_bytes)

    suffix = raw_path.suffix.lower()
    text = ""
    if suffix == ".docx":
        text = extract_docx_text(raw_path)
    elif suffix == ".pdf":
        text = extract_pdf_text(raw_path)
        if len(text) < 100 and item.get("html_fallback_url"):
            page_bytes = http_bytes(
                item["html_fallback_url"], referer="https://htsfwb.samr.gov.cn/"
            )
            page_html = page_bytes.decode("utf-8", errors="replace")
            text = extract_article_from_html(page_html, item["title"])
    elif suffix == ".doc":
        page_bytes = http_bytes(item["url"], referer="https://htsfwb.samr.gov.cn/")
        page_html = page_bytes.decode("utf-8", errors="replace")
        text = extract_article_from_html(page_html, item["title"])
    for stale_path in raw_dir.glob(f"{declared_path.stem}.*"):
        if stale_path != raw_path and stale_path.suffix.lower() in {".doc", ".docx", ".pdf"}:
            stale_path.unlink()
    text_path = text_dir / f"{raw_path.stem}.txt"
    if text:
        text_path.write_text(text, encoding="utf-8")

    return {
        "id": item["id"],
        "corpus_type": "contract_template",
        "title": item["title"],
        "version_code": item["version_code"],
        "jurisdiction": item["jurisdiction"],
        "authority": item["authority"],
        "status": item["status"],
        "is_blank_template": True,
        "canonical_url": item["url"],
        "download_url": item["download_url"],
        "raw_file": str(raw_path.relative_to(ROOT)).replace("\\", "/"),
        "text_file": (
            str(text_path.relative_to(ROOT)).replace("\\", "/") if text else None
        ),
        "char_count": len(text),
        "sha256": sha256_bytes(raw_bytes),
        "fetched_at": now_iso(),
        "notes": (
            "官方附件已保存；旧版 .doc 需用 Word/LibreOffice 转文本"
            if suffix == ".doc"
            else (
                "由官方附件直接提取"
                if text
                else "官方附件已保存；PDF 未提取到可搜索文本，可能为扫描件，需 OCR"
            )
        ),
    }


def write_jsonl(path: Path, records: list[dict[str, Any]]) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("w", encoding="utf-8", newline="\n") as handle:
        for record in records:
            handle.write(json.dumps(record, ensure_ascii=False, sort_keys=True) + "\n")


def read_jsonl(path: Path) -> list[dict[str, Any]]:
    if not path.exists():
        return []
    return [
        json.loads(line)
        for line in path.read_text(encoding="utf-8").splitlines()
        if line.strip()
    ]


def write_snapshot_summary(
    laws: list[dict[str, Any]], contracts: list[dict[str, Any]]
) -> None:
    summary = {
        "schema_version": "1.0",
        "generated_at": now_iso(),
        "law_count": len(laws),
        "contract_template_count": len(contracts),
        "law_chars": sum(item.get("char_count", 0) for item in laws),
        "contract_chars": sum(item.get("char_count", 0) for item in contracts),
        "laws": laws,
        "contracts": contracts,
    }
    path = CORPUS_ROOT / "06_manifests" / "snapshot_summary.json"
    path.write_text(
        json.dumps(summary, ensure_ascii=False, indent=2) + "\n",
        encoding="utf-8",
    )


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--only",
        choices=("all", "laws", "contracts"),
        default="all",
        help="只刷新指定类别",
    )
    parser.add_argument(
        "--keep-raw",
        action="store_true",
        help="兼容参数；原始附件默认保留，便于审计",
    )
    args = parser.parse_args()

    registry = json.loads(REGISTRY_PATH.read_text(encoding="utf-8"))
    collected_laws: list[dict[str, Any]] = []
    collected_contracts: list[dict[str, Any]] = []
    failures: list[dict[str, str]] = []
    existing_laws = {
        record["id"]: record
        for record in read_jsonl(CORPUS_ROOT / "01_laws" / "index.jsonl")
    }
    existing_contracts = {
        record["id"]: record
        for record in read_jsonl(CORPUS_ROOT / "02_contract_templates" / "index.jsonl")
    }

    if args.only in {"all", "laws"}:
        for item in registry["laws"]:
            try:
                if item["kind"] == "flk_docx":
                    record = collect_flk_law(item)
                elif item["kind"] == "gov_html":
                    record = collect_html_law(item)
                else:
                    raise ValueError(f"未知法规来源类型: {item['kind']}")
                collected_laws.append(record)
                print(f"[OK] law: {record['title']} ({record['char_count']} chars)")
            except Exception as exc:
                failures.append({"type": "law", "id": item["id"], "error": str(exc)})
                print(f"[FAIL] law: {item['id']}: {exc}")
                if item["id"] in existing_laws:
                    collected_laws.append(existing_laws[item["id"]])
        write_jsonl(
            CORPUS_ROOT / "01_laws" / "index.jsonl",
            collected_laws,
        )

    if args.only in {"all", "contracts"}:
        for item in registry["contracts"]:
            try:
                record = collect_contract(item)
                collected_contracts.append(record)
                print(
                    f"[OK] contract: {record['title']} "
                    f"({record['char_count']} chars, {record['raw_file']})"
                )
            except Exception as exc:
                failures.append(
                    {"type": "contract", "id": item["id"], "error": str(exc)}
                )
                print(f"[FAIL] contract: {item['id']}: {exc}")
                if item["id"] in existing_contracts:
                    collected_contracts.append(existing_contracts[item["id"]])
        write_jsonl(
            CORPUS_ROOT / "02_contract_templates" / "index.jsonl",
            collected_contracts,
        )

    if args.only == "all":
        write_snapshot_summary(collected_laws, collected_contracts)

    failure_path = CORPUS_ROOT / "06_manifests" / "collection_failures.json"
    failure_path.write_text(
        json.dumps(failures, ensure_ascii=False, indent=2) + "\n",
        encoding="utf-8",
    )
    if failures:
        raise SystemExit(1)

    print(f"完成：laws={len(collected_laws)}, contracts={len(collected_contracts)}")


if __name__ == "__main__":
    main()
