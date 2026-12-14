from __future__ import annotations

import json
import math
import os
import threading
from collections import Counter, defaultdict
from pathlib import Path
from typing import Any, Sequence

from .embeddings import lexical_tokens


class PersistentBm25Index:
    """Versioned BM25/Okapi inverted index for active domain chunks."""

    def __init__(self, persist_path: str, *, k1: float = 1.5, b: float = 0.75):
        self.persist_path = Path(persist_path)
        self.k1 = float(k1)
        self.b = float(b)
        self._indexes: dict[str, dict[str, Any]] = {}
        self._lock = threading.RLock()
        self._loaded = False

    def ensure_ready(self) -> None:
        with self._lock:
            if self._loaded:
                return
            if self.persist_path.exists():
                payload = json.loads(self.persist_path.read_text(encoding="utf-8"))
                self._indexes = payload.get("indexes", {})
            self._loaded = True

    def replace_index(self, index_version_id: str, records: Sequence[dict[str, Any]]) -> None:
        self.ensure_ready()
        documents: dict[str, dict[str, Any]] = {}
        postings: dict[str, list[str]] = defaultdict(list)
        lengths = []
        for record in records:
            chunk_id = str(record["chunk_id"])
            tokens = [str(item) for item in record.get("tokens") or lexical_tokens(str(record.get("text", "")))]
            counts = Counter(tokens)
            documents[chunk_id] = {
                "document_version_id": str(record["document_version_id"]),
                "length": len(tokens),
                "term_counts": dict(counts),
            }
            for token in counts:
                postings[token].append(chunk_id)
            lengths.append(len(tokens))
        with self._lock:
            self._indexes[str(index_version_id)] = {
                "documents": documents,
                "postings": dict(postings),
                "average_length": sum(lengths) / max(1, len(lengths)),
                "k1": self.k1,
                "b": self.b,
            }
            self._save()

    def delete_index(self, index_version_id: str) -> None:
        self.ensure_ready()
        with self._lock:
            self._indexes.pop(str(index_version_id), None)
            self._save()

    def search(
        self,
        query: str,
        index_version_ids: Sequence[str],
        document_version_ids: Sequence[str],
        limit: int = 10,
    ) -> list[dict[str, Any]]:
        self.ensure_ready()
        allowed_indexes = {str(item) for item in index_version_ids}
        allowed_versions = {str(item) for item in document_version_ids}
        if not allowed_indexes or not allowed_versions:
            return []
        scores: dict[str, float] = defaultdict(float)
        for index_id in allowed_indexes:
            index = self._indexes.get(index_id)
            if not index:
                continue
            documents = index["documents"]
            postings = index["postings"]
            document_count = len(documents)
            average_length = float(index["average_length"] or 1.0)
            for token in lexical_tokens(query):
                chunk_ids = postings.get(token, [])
                if not chunk_ids:
                    continue
                document_frequency = len(chunk_ids)
                inverse_document_frequency = math.log(
                    1.0 + (document_count - document_frequency + 0.5) / (document_frequency + 0.5)
                )
                for chunk_id in chunk_ids:
                    document = documents[chunk_id]
                    if document["document_version_id"] not in allowed_versions:
                        continue
                    term_frequency = float(document["term_counts"].get(token, 0))
                    length = float(document["length"])
                    denominator = term_frequency + self.k1 * (
                        1.0 - self.b + self.b * length / average_length
                    )
                    if denominator:
                        scores[chunk_id] += inverse_document_frequency * (
                            term_frequency * (self.k1 + 1.0) / denominator
                        )
        ranked = sorted(scores.items(), key=lambda item: (-item[1], item[0]))[: max(0, limit)]
        return [{"chunk_id": chunk_id, "score": float(score)} for chunk_id, score in ranked]


    def count(self, index_version_id: str) -> int:
        self.ensure_ready()
        return len(self._indexes.get(str(index_version_id), {}).get("documents", {}))

    def health(self) -> bool:
        try:
            self.ensure_ready()
            return True
        except (OSError, ValueError, TypeError):
            return False

    def _save(self) -> None:
        self.persist_path.parent.mkdir(parents=True, exist_ok=True)
        temporary = self.persist_path.with_suffix(self.persist_path.suffix + ".tmp")
        temporary.write_text(
            json.dumps({"version": 1, "indexes": self._indexes}, ensure_ascii=False),
            encoding="utf-8",
        )
        os.replace(temporary, self.persist_path)
