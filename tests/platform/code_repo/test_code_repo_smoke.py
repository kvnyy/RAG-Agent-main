"""code_repo 域插件契约冒烟测试。

全部使用合成 fixture 与假对象，不访问网络、不依赖 LLM API；
rank_bm25 相关用例在依赖缺失时自动 skip。
"""

from __future__ import annotations

import importlib

import pytest

from backend.app.plugins.code_repo.bm25_retriever import CodeBm25Retriever, code_tokenize
from backend.app.plugins.code_repo.citation_validator import validate_answer_citations
from backend.app.plugins.code_repo.evidence import (
    CodeEvidenceUnit,
    CodeLocator,
    SourceType,
    UnitStatus,
)
from backend.app.plugins.code_repo.evidence_fusion import classify_relation, fuse_evidence
from backend.app.plugins.code_repo.ircot import IrcotConfig, IrcotController
from backend.app.plugins.code_repo.openwiki import OpenWikiAdapter
from backend.app.plugins.code_repo.openwiki.adapter import parse_repo_resource
from backend.app.plugins.code_repo.pack import CodeRepoPack
from backend.app.plugins.code_repo.parsers import build_repo_knowledge_base, parse_python_file, split_markdown
from backend.app.plugins.code_repo.router import extract_structural_features, route_query

REPO = "psf/requests"
COMMIT = "0123456789abcdef0123456789abcdef01234567"


def _unit(text: str, *, source=SourceType.SOURCE_CODE, path="", symbol="", lines=None, status=UnitStatus.VERIFIED):
    locator = CodeLocator(
        repo=REPO,
        commit_hash=COMMIT,
        path=path,
        symbol=symbol,
        line_start=lines[0] if lines else None,
        line_end=lines[1] if lines else None,
    )
    return CodeEvidenceUnit(
        text=text, source_type=source, scope=REPO, version={"commit": COMMIT}, locator=locator, status=status
    )


def test_locator_citation_string_and_unit_id_idempotent():
    unit = _unit("def send(): ...", path="requests/sessions.py", symbol="def Session.send", lines=(10, 20))
    assert unit.locator.citation_string() == f"{REPO}@{COMMIT[:10]}:requests/sessions.py#L10-L20 (def Session.send)"
    again = CodeEvidenceUnit(
        text=unit.text,
        source_type=unit.source_type,
        scope=unit.scope,
        version=unit.version,
        locator=unit.locator,
        status=unit.status,
    )
    assert again.unit_id == unit.unit_id  # 同定位同内容 → 幂等 ID


def test_python_parser_records_symbols_and_line_ranges():
    source = (
        '"""模块说明。"""\n'
        "class Session:\n"
        "    def send(self, url):\n"
        "        return url\n"
        "\n"
        "def top_level():\n"
        "    return 1\n"
    )
    units = parse_python_file(source, repo=REPO, commit_hash=COMMIT, relative_path="requests/sessions.py", scope=REPO)
    symbols = {unit.locator.symbol for unit in units}
    assert "class Session" in symbols
    assert "def Session.send" in symbols
    assert "def top_level" in symbols
    send = next(unit for unit in units if unit.locator.symbol == "def Session.send")
    assert send.locator.line_start == 3 and send.locator.line_end == 4
    assert all(unit.status == UnitStatus.VERIFIED for unit in units)


def test_python_parser_syntax_error_falls_back_to_full_file():
    units = parse_python_file("def broken(:\n", repo=REPO, commit_hash=COMMIT, relative_path="x.py", scope=REPO)
    assert len(units) == 1 and units[0].metadata["parse_note"] == "ast_parse_failed_full_file"


def test_markdown_splitter_keeps_heading_path():
    text = "# 标题一\n\n段落 A\n\n## 子节\n\n段落 B\n"
    sections = split_markdown(text)
    assert sections[0].title_path == ("标题一",)
    assert sections[1].title_path == ("标题一", "子节")
    assert "段落 B" in sections[1].body


def test_openwiki_missing_directory_is_unavailable_and_safe():
    adapter = OpenWikiAdapter("D:/nonexistent/openwiki-root")
    status = adapter.probe()
    assert status.available is False
    assert adapter.load_wiki_units(repo=REPO, commit_hash=COMMIT) == []  # 退路不抛异常


def test_openwiki_synthetic_wiki_backlink_marks_verified(tmp_path):
    wiki = tmp_path / "wiki"
    wiki.mkdir()
    (wiki / "session.md").write_text(
        "# Session 说明\n\n会话封装见 [send](requests/sessions.py#L10-L20)。\n",
        encoding="utf-8",
    )
    units = OpenWikiAdapter(str(wiki)).load_wiki_units(repo=REPO, commit_hash=COMMIT)
    assert len(units) == 1
    assert units[0].source_type == SourceType.OPENWIKI_WIKI
    assert units[0].status == UnitStatus.VERIFIED
    assert "requests/sessions.py#L10-L20" in units[0].metadata["source_backlinks"]


def test_parse_repo_resource_uri_real_schema():
    line_level = parse_repo_resource("repo://src/claims/core/types.ts#L1-L34")
    assert line_level == {"path": "src/claims/core/types.ts", "line_start": 1, "line_end": 34}
    file_level = parse_repo_resource("repo://src/agent/prompt.ts")
    assert file_level == {"path": "src/agent/prompt.ts"}
    assert parse_repo_resource("https://example.com/doc") == {}


def test_openwiki_real_schema_sidecars_ground_claims(tmp_path):
    """按 OpenWiki 0.9.x 真实落盘结构构造：manifest + 内容页 + .claims sidecar。"""
    import json

    wiki = tmp_path / "openwiki"
    (wiki / "concepts").mkdir(parents=True)
    (wiki / ".claims" / "concepts").mkdir(parents=True)
    (wiki / "concepts" / "grounded.md").write_text(
        "---\ntype: concept\ntitle: T\n---\n# 标题\n\n正文事实。\n",
        encoding="utf-8",
    )
    sidecar = {
        "schemaVersion": 1,
        "pageVersion": "sha256:abc",
        "verification": {"by": "openwiki/0.9.0", "at": "2026-12-01T00:00:00Z"},
        "claims": [
            {
                "id": "claim_1",
                "statement": "ClaimsStore 负责 Claims 的持久化。",
                "evidence": [
                    {"resource": "repo://src/claims/store.ts#L81-L117", "version": "repo-lines-v1:sha256:xx"},
                    {"resource": "repo://src/claims/runtime.ts", "version": "repo-lines-v1:sha256:yy"},
                ],
            }
        ],
    }
    (wiki / ".claims" / "concepts" / "grounded.json").write_text(
        json.dumps(sidecar, ensure_ascii=False), encoding="utf-8"
    )
    (wiki / ".page-manifest.json").write_text(
        json.dumps(
            {
                "schemaVersion": 1,
                "pages": {
                    "/openwiki/concepts/grounded.md": {
                        "pageVersion": "sha256:abc",
                        "completedBy": "openwiki/0.9.0",
                        "gitHead": COMMIT,
                    }
                },
            }
        ),
        encoding="utf-8",
    )
    # 导航页无 sidecar，不应导致失败。
    (wiki / "index.md").write_text("# 导航\n", encoding="utf-8")

    adapter = OpenWikiAdapter(str(wiki))
    status = adapter.probe()
    assert status.available and status.sidecar_count == 1 and status.git_head == COMMIT

    units = adapter.load_wiki_units(repo=REPO, commit_hash=COMMIT)
    claim_units = [u for u in units if u.metadata.get("grounded") == "true"]
    assert len(claim_units) == 1
    claim = claim_units[0]
    assert claim.status == UnitStatus.VERIFIED
    assert claim.locator.path == "src/claims/store.ts"  # 取首条证据做主定位
    assert claim.locator.line_start == 81 and claim.locator.line_end == 117
    assert claim.metadata["claim_id"] == "claim_1"
    # 页面章节单元也存在，且 front matter 已被剥离。
    assert any(u.locator.wiki_page.endswith("grounded.md") and "type: concept" not in u.text for u in units)
    assert all(u.locator.commit_hash == COMMIT for u in units)


def test_repo_walker_builds_two_source_manifest(tmp_path):
    (tmp_path / "pkg").mkdir()
    (tmp_path / "pkg" / "mod.py").write_text("def f():\n    return 1\n", encoding="utf-8")
    (tmp_path / "README.md").write_text("# 项目\n\n说明文字\n", encoding="utf-8")
    (tmp_path / "data.bin").write_text("binary", encoding="utf-8")
    units, manifest = build_repo_knowledge_base(str(tmp_path), repo=REPO, commit_hash=COMMIT)
    assert manifest.unit_counts[SourceType.SOURCE_CODE.value] >= 1
    assert manifest.unit_counts[SourceType.PROJECT_DOC.value] == 1
    assert "data.bin" in manifest.skipped_files
    assert {unit.locator.commit_hash for unit in units} == {COMMIT}


def test_router_routes_by_structural_features():
    flow = extract_structural_features("梳理 Session.send 到适配器的跨文件调用链")
    assert flow.evidence_span == "cross_file" and flow.flow_ordered
    assert route_query(flow)[0] == "multi_hop"

    greeting = extract_structural_features("你好，你能做什么")
    assert route_query(greeting)[0] == "direct"

    point = extract_structural_features("Session 类定义在哪个文件？")
    assert route_query(point)[0] == "single_hop"  # 仓库专属事实必须检索


def test_relation_classification_four_categories():
    a = _unit("x", path="pkg/a.py", symbol="def send", lines=(1, 2))
    duplicate = _unit("x", path="pkg/a.py", symbol="def send", lines=(1, 2))
    near_name = _unit("y", path="pkg/b.py", symbol="def send", lines=(4, 5))
    other_commit = _unit("z", path="pkg/a.py", symbol="def send", lines=(1, 2))
    other_commit.locator = CodeLocator(repo=REPO, commit_hash="f" * 40, path="pkg/a.py", symbol="def send")

    assert classify_relation(a, duplicate) == "duplicate_consistent"
    assert classify_relation(a, near_name) == "near_name_distinct"
    assert classify_relation(a, other_commit) == "version_conflict"


def test_fuse_evidence_marks_conflict_and_keeps_near_name():
    a = _unit("x", path="pkg/a.py", symbol="def send", lines=(1, 2))
    near = _unit("y", path="pkg/b.py", symbol="def send", lines=(4, 5))
    conflict = CodeEvidenceUnit(
        text="z",
        source_type=SourceType.SOURCE_CODE,
        scope=REPO,
        version={"commit": "f" * 40},
        locator=CodeLocator(repo=REPO, commit_hash="f" * 40, path="pkg/a.py", symbol="def send"),
    )
    result = fuse_evidence([a, near, conflict])
    assert len(result.kept) == 3  # 近名异实体不合并
    assert result.conflicts and a.status == UnitStatus.CONFLICT


def test_ircot_dedupes_and_stops_without_gold_answer():
    unit_a = _unit("def helper():\n    pass", path="pkg/a.py", symbol="def helper", lines=(1, 2))

    def fake_retriever(_query, _top_k):
        from backend.app.plugins.code_repo.bm25_retriever import Bm25Hit

        return [Bm25Hit(unit=unit_a, score=1.0)]

    controller = IrcotController(fake_retriever, IrcotConfig(max_rounds=5, max_retrieval_calls=10, patience=2))
    result = controller.run("helper 被谁调用？")
    assert result.retrieval_calls >= 2
    assert len(result.evidence) == 1  # 访问去重：同一单元不重复入上下文
    assert result.stop_signal in {"call_graph_closed", "zero_marginal_gain_streak", "budget_exhausted"}


def test_citation_validator_reports_unbound_and_checks_lines(tmp_path):
    unit = _unit("x", path="pkg/a.py", symbol="def f", lines=(1, 2))
    report = validate_answer_citations("结论 [1] 与越界 [2]。", [unit])
    assert report.unbound_markers == [2]
    assert report.checks[0].resolvable

    repo_root = tmp_path
    (repo_root / "pkg").mkdir()
    source_file = repo_root / "pkg" / "a.py"
    source_file.write_text("def f():\n    return 1\n", encoding="utf-8")
    ok = validate_answer_citations("见 [1]", [unit], repo_root=str(repo_root))
    assert ok.checks[0].backlink_ok

    unit_bad = _unit("x", path="pkg/a.py", symbol="def f", lines=(99, 100))
    bad = validate_answer_citations("见 [1]", [unit_bad], repo_root=str(repo_root))
    assert not bad.checks[0].backlink_ok


def test_pack_falls_back_to_two_sources_without_wiki(tmp_path):
    (tmp_path / "mod.py").write_text("def f():\n    return 1\n", encoding="utf-8")
    kb = CodeRepoPack().build_knowledge_base(
        str(tmp_path),
        repo=REPO,
        commit_hash=COMMIT,
        wiki_root=str(tmp_path / "missing-wiki"),
    )
    assert kb.sources_enabled == [SourceType.SOURCE_CODE.value, SourceType.PROJECT_DOC.value]
    assert "不存在" in kb.openwiki_reason


def test_code_tokenizer_splits_snake_case_and_dotted_symbols():
    tokens = code_tokenize("Session.resolve_redirect in requests/sessions.py")
    assert "session" in tokens and "resolve" in tokens and "redirect" in tokens


@pytest.mark.skipif(
    importlib.util.find_spec("rank_bm25") is None,
    reason="rank_bm25 未安装",
)
def test_bm25_retriever_finds_symbol_unit():
    target = _unit("class Session:\n    def send(self): ...", path="requests/sessions.py", symbol="class Session")
    other = _unit("def unrelated(): ...", path="requests/utils.py", symbol="def unrelated")
    retriever = CodeBm25Retriever([target, other])
    hits = retriever.search("Session send 会话", top_k=2)
    assert hits and hits[0].unit.unit_id == target.unit_id
