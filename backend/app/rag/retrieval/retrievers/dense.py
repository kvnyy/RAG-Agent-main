from __future__ import annotations

from dataclasses import replace

from ...contracts.retrieval import EvidenceCandidate


def hydrate_candidates(hits, plan, retriever_name, document_store):
    scope = plan.scope.index_filter()
    records = document_store.get_chunks([str(hit["chunk_id"]) for hit in hits], scope)
    by_id = {str(record["chunk_id"]): record for record in records}
    candidates = []
    for rank, hit in enumerate(hits, 1):
        record = by_id.get(str(hit["chunk_id"]))
        if record is None:
            continue
        index_version_id = record.get("index_version_id")
        if not index_version_id and len(plan.scope.index_version_ids) == 1:
            index_version_id = plan.scope.index_version_ids[0]
        candidate = EvidenceCandidate(
            evidence_id=str(record["chunk_id"]), chunk_id=str(record["chunk_id"]),
            document_id=str(record["document_id"]), document_version_id=str(record["document_version_id"]),
            index_version_id=str(index_version_id or ""), text=str(record["text"]),
            retriever=retriever_name, raw_score=float(hit.get("score", 0.0)),
            normalized_score=float(hit.get("score", 0.0)), document_name=str(record.get("document_name", "")),
            page=record.get("page"), section=str(record.get("section", "")),
            provenance={"query": plan.original_question, "rank": rank, "scope_applied": True},
            metadata=dict(record.get("metadata") or {}),
        )
        candidates.append(candidate)
    return candidates


class DenseRetriever:
    capabilities = frozenset()

    def __init__(self, vector_store, embedding, document_store):
        self.vector_store = vector_store
        self.embedding = embedding
        self.document_store = document_store

    def retrieve(self, plan):
        results = []
        for query in plan.queries:
            hits = self.vector_store.search(self.embedding.embed_query(query), plan.scope.index_filter(), plan.candidate_limit)
            hydrated = hydrate_candidates(hits, plan, "dense", self.document_store)
            results.extend(
                replace(item, provenance={**item.provenance, "query": query}) for item in hydrated
            )
        return results
