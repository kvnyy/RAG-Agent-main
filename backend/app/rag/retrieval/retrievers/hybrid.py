from __future__ import annotations

from concurrent.futures import ThreadPoolExecutor


class HybridRetriever:
    capabilities = frozenset()

    def __init__(self, retrievers, *, max_workers: int = 2):
        self.retrievers = tuple(retrievers)
        self.max_workers = max_workers

    def retrieve(self, plan):
        if len(self.retrievers) < 2:
            return [candidate for retriever in self.retrievers for candidate in retriever.retrieve(plan)]
        with ThreadPoolExecutor(max_workers=min(self.max_workers, len(self.retrievers))) as executor:
            futures = [executor.submit(retriever.retrieve, plan) for retriever in self.retrievers]
            return [candidate for future in futures for candidate in future.result()]
