"""代码仓库域装配门面。

把仓库遍历、OpenWiki 容错接入和检索器组装成一个入口；OpenWiki 不可用
时自动退回两源知识库，并在返回结果中显式标注实际启用的来源。
"""

from __future__ import annotations

from dataclasses import dataclass, field

from .bm25_retriever import CodeBm25Retriever
from .evidence import CodeEvidenceUnit, SourceType
from .openwiki import OpenWikiAdapter
from .parsers.repo_walker import RepoManifest, build_repo_knowledge_base


@dataclass(slots=True)
class CodeRepoKnowledgeBase:
    units: list[CodeEvidenceUnit]
    manifest: RepoManifest
    sources_enabled: list[str] = field(default_factory=list)
    openwiki_reason: str = ""

    def retriever(self) -> CodeBm25Retriever:
        return CodeBm25Retriever(self.units)

    def units_of(self, source_type: SourceType) -> list[CodeEvidenceUnit]:
        return [unit for unit in self.units if unit.source_type == source_type]


class CodeRepoPack:
    """与 LegalLeaseRiskPack 平级的领域包入口。"""

    name = "code_repo"
    version = "0.1.0"
    capabilities = {"domain.code_repo_qa"}

    def build_knowledge_base(
        self,
        repo_root: str,
        *,
        repo: str,
        commit_hash: str,
        wiki_root: str | None = None,
    ) -> CodeRepoKnowledgeBase:
        units, manifest = build_repo_knowledge_base(
            repo_root,
            repo=repo,
            commit_hash=commit_hash,
        )
        sources = [SourceType.SOURCE_CODE.value, SourceType.PROJECT_DOC.value]
        openwiki_reason = ""
        if wiki_root:
            adapter = OpenWikiAdapter(wiki_root)
            status = adapter.probe()
            if status.available:
                wiki_units = adapter.load_wiki_units(repo=repo, commit_hash=commit_hash)
                units.extend(wiki_units)
                manifest.unit_counts[SourceType.OPENWIKI_WIKI.value] = len(wiki_units)
                sources.append(SourceType.OPENWIKI_WIKI.value)
            else:
                openwiki_reason = status.reason
        return CodeRepoKnowledgeBase(
            units=units,
            manifest=manifest,
            sources_enabled=sources,
            openwiki_reason=openwiki_reason,
        )

    @staticmethod
    def pilot_workflow() -> dict:
        """pilot 工作流模板（阶段在 container 注册后即可激活）。"""
        return {
            "workflow_name": "code_repo_pilot_v1",
            "stages": [
                {"type": "code_repo.routing", "config": {}},
                {"type": "retrieval.adaptive", "config": {"direct_answer_enabled": True}},
                {"type": "ranking.rerank", "config": {"top_k": 8}},
                {"type": "context.assemble", "config": {"max_context_tokens": 6000}},
                {"type": "generation.answer", "config": {"max_tokens": 1000}},
                {"type": "validation.citation", "config": {}},
            ],
        }
