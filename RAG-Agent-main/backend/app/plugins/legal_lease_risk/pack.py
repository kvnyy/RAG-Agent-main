from __future__ import annotations

from typing import Any

from ...infrastructure.parsing import chunk_text
from .rules import scan_clause


class LegalLeaseRiskPack:
    name = "legal_lease_risk"
    version = "1.0.0"
    capabilities = {"domain.lease_risk_scan"}

    def scan(self, text: str) -> dict[str, Any]:
        chunks = chunk_text(text, max_chars=500)
        risks: list[dict[str, Any]] = []
        high_count = 0
        for clause, section, _page in chunks:
            for finding in scan_clause(clause):
                if finding["severity"] == "high":
                    high_count += 1
                risks.append(
                    {
                        "risk": finding["severity"],
                        "clause": clause[:300],
                        "explanation": finding["reason"],
                        "suggestion": "建议结合适用法律、合同整体约定和具体交易背景复核并调整条款。",
                        "clause_no": self._clause_number(clause),
                        "section": section,
                    }
                )
        return {
            "overall_risk": "高" if high_count else ("中" if risks else "低"),
            "risk_items": risks,
            "summary": f"领域插件共识别 {len(risks)} 个待复核风险点。",
            "high_count": high_count,
            "medium_count": len(risks) - high_count,
            "low_count": 0,
            "total": len(chunks),
        }

    @staticmethod
    def _clause_number(text: str) -> str:
        import re

        match = re.search(r"第[一二三四五六七八九十百千万0-9]+条", text)
        return match.group(0) if match else ""
