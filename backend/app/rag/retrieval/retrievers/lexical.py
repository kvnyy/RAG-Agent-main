from __future__ import annotations

from .dense import hydrate_candidates


class LexicalRetriever:
    capabilities = frozenset()

    def __init__(self, lexical_store, document_store):
        self.lexical_store = lexical_store
        self.document_store = document_store

    def retrieve(self, plan):
        results = []
        for query in plan.queries:
            hits = self.lexical_store.search(
                query, plan.scope.index_version_ids, plan.scope.document_version_ids, plan.candidate_limit,
            )
            results.extend(hydrate_candidates(hits, plan, "lexical", self.document_store))
        return results
