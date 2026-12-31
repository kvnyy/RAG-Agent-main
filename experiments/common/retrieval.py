"""Deterministic code-aware BM25 baseline shared across experiment arms."""

import re
from dataclasses import dataclass

from rank_bm25 import BM25Okapi

from .evidence import Evidence, Role


@dataclass(frozen=True, slots=True)
class Hit:
    evidence: Evidence
    score: float


def code_tokenize(text: str) -> list[str]:
    tokens = []
    for token in re.findall(r"[a-zA-Z0-9_]+|[㐀-鿿]+", text):
        if token[0].isascii():
            parts = [p.lower() for p in re.split(r"_+|(?<=[a-z0-9])(?=[A-Z])", token) if p]
            tokens.extend(parts)
            if len(parts) > 1:
                tokens.append(token.lower())
        else:
            tokens.extend(token)
            tokens.extend(token[i:i + 2] for i in range(len(token) - 1))
    return tokens


class Retriever:
    def __init__(self, evidence: tuple[Evidence, ...]):
        self.evidence = tuple(e for e in evidence if e.role != Role.WIKI)
        tokens = [code_tokenize(f"{e.text}\n{e.symbol}\n{e.section}") for e in self.evidence]
        self.index = BM25Okapi(tokens, epsilon=0.0) if any(tokens) else None
        # BM25Okapi uses a nonpositive IDF for terms in at least half the corpus.
        # A positive IDF keeps exact matches useful in tiny or single-source fixtures.
        if self.index is not None:
            from math import log1p

            frequencies = {}
            for doc in self.index.doc_freqs:
                for term in doc:
                    frequencies[term] = frequencies.get(term, 0) + 1
            self.index.idf = {term: log1p((len(tokens) - n + 0.5) / (n + 0.5)) for term, n in frequencies.items()}

    def rank(self, query: str) -> tuple[Hit, ...]:
        if self.index is None:
            return ()
        scores = self.index.get_scores(list(dict.fromkeys(code_tokenize(query))))
        values = [Hit(item, float(score)) for item, score in zip(self.evidence, scores, strict=True) if score > 0]
        return tuple(sorted(values, key=lambda h: (-h.score, h.evidence.coordinate)))
