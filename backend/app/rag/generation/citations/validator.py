from __future__ import annotations

from ...contracts.base import ContractError
from ...contracts.generation import Citation


class CitationValidator:
    def validate(self, result, evidence):
        by_id = evidence.by_id()
        citations = []
        for index, evidence_id in enumerate(result.used_evidence_ids, 1):
            candidate = by_id.get(evidence_id)
            if candidate is None:
                raise ContractError(f"Citation references unknown evidence: {evidence_id}")
            citations.append(Citation(
                evidence_id=evidence_id, chunk_id=candidate.chunk_id, document_id=candidate.document_id,
                document_version_id=candidate.document_version_id, index=index,
                document_name=candidate.document_name, page=candidate.page, section=candidate.section,
                quote=candidate.text[:400], score=candidate.normalized_score,
            ))
        return tuple(citations)
