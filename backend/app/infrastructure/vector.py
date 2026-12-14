from __future__ import annotations

import json
import math
import os
import threading
import uuid
from collections.abc import Sequence
from typing import Any

from ..domain.errors import DependencyUnavailableError
from .embeddings import HashEmbedding, lexical_tokens, sparse_vector


def _cosine(left: Sequence[float], right: Sequence[float]) -> float:
    if len(left) != len(right):
        raise ValueError(
            f"查询向量与索引向量维度不一致（{len(left)} != {len(right)}），请使用相同 Embedding 配置重建索引。"
        )
    numerator = sum(a * b for a, b in zip(left, right, strict=False))
    l_norm = math.sqrt(sum(a * a for a in left)) or 1.0
    r_norm = math.sqrt(sum(b * b for b in right)) or 1.0
    return numerator / (l_norm * r_norm)


def _rrf(ranked_lists: list[list[str]], k: int = 60) -> list[tuple[str, float]]:
    scores: dict[str, float] = {}
    for ranked in ranked_lists:
        for rank, chunk_id in enumerate(ranked, 1):
            scores[chunk_id] = scores.get(chunk_id, 0.0) + 1.0 / (k + rank)
    return sorted(scores.items(), key=lambda item: item[1], reverse=True)


def _point_id(index_version_id: str, chunk_id: str) -> str:
    return str(uuid.uuid5(uuid.NAMESPACE_URL, f"rag-index:{index_version_id}:chunk:{chunk_id}"))


class MemoryVectorIndex:
    def __init__(self, dimensions: int = 384, persist_path: str | None = None):
        self.dimensions = dimensions
        self.embedding = HashEmbedding(dimensions)
        self.records: dict[str, dict[str, Any]] = {}
        self._ready = False
        self.persist_path = persist_path
        self._lock = threading.Lock()
        self._load()

    def ensure_ready(self) -> None:
        self._ready = True

    def health(self) -> bool:
        return self._ready

    def upsert(self, index_version_id: str, records: Sequence[dict[str, Any]]) -> None:
        with self._lock:
            for record in records:
                self.records[f"{index_version_id}:{record['chunk_id']}"] = {
                    **record,
                    "tokens": record.get("tokens") or lexical_tokens(record["text"]),
                    "index_version_id": index_version_id,
                }
            self._save()

    def delete_index(self, index_version_id: str) -> None:
        with self._lock:
            self.records = {
                key: value
                for key, value in self.records.items()
                if value.get("index_version_id") != index_version_id
            }
            self._save()

    def search_dense(
        self,
        query: str,
        index_version_ids: Sequence[str],
        document_version_ids: Sequence[str],
        limit: int = 30,
        embedding=None,
    ) -> list[dict[str, Any]]:
        if not index_version_ids or not document_version_ids:
            return []
        allowed_versions = set(index_version_ids)
        allowed_docs = set(document_version_ids)
        candidates = [
            record
            for record in self.records.values()
            if record.get("index_version_id") in allowed_versions
            and record.get("document_version_id") in allowed_docs
        ]
        embedder = embedding or self.embedding
        query_dense = embedder.embed_query(query)
        ranked = sorted(
            (
                (str(item["chunk_id"]), _cosine(query_dense, item["dense_vector"]))
                for item in candidates
            ),
            key=lambda item: item[1],
            reverse=True,
        )[: max(0, limit)]
        return [{"chunk_id": chunk_id, "score": float(score)} for chunk_id, score in ranked]


    def search_vector(
        self,
        query_vector: Sequence[float],
        index_version_ids: Sequence[str],
        document_version_ids: Sequence[str],
        limit: int = 30,
    ) -> list[dict[str, Any]]:
        if not index_version_ids or not document_version_ids:
            return []
        allowed_indexes = set(index_version_ids)
        allowed_versions = set(document_version_ids)
        candidates = [
            record for record in self.records.values()
            if record.get("index_version_id") in allowed_indexes
            and record.get("document_version_id") in allowed_versions
        ]
        ranked = sorted(
            ((str(item["chunk_id"]), _cosine(query_vector, item["dense_vector"])) for item in candidates),
            key=lambda item: item[1], reverse=True,
        )[: max(0, limit)]
        return [{"chunk_id": chunk_id, "score": float(score)} for chunk_id, score in ranked]

    def search(
        self,
        query: str,
        index_version_ids: Sequence[str],
        document_version_ids: Sequence[str],
        limit: int = 30,
    ) -> list[dict[str, Any]]:
        if not index_version_ids or not document_version_ids:
            return []
        allowed_versions = set(index_version_ids)
        allowed_docs = set(document_version_ids)
        candidates = [
            record
            for record in self.records.values()
            if record.get("index_version_id") in allowed_versions
            and record.get("document_version_id") in allowed_docs
        ]
        query_dense = self.embedding.embed_query(query)
        dense_ranked = sorted(
            candidates,
            key=lambda item: _cosine(query_dense, item["dense_vector"]),
            reverse=True,
        )[: max(limit * 3, 30)]
        query_terms = set(lexical_tokens(query))
        sparse_ranked = sorted(
            candidates,
            key=lambda item: len(query_terms & set(item.get("tokens", []))) / (len(query_terms) or 1),
            reverse=True,
        )[: max(limit * 3, 30)]
        fused = _rrf(
            [
                [str(item["chunk_id"]) for item in dense_ranked],
                [str(item["chunk_id"]) for item in sparse_ranked],
            ]
        )[:limit]
        by_id = {str(item["chunk_id"]): item for item in candidates}
        return [{"chunk_id": chunk_id, "score": score} for chunk_id, score in fused if chunk_id in by_id]

    def _load(self) -> None:
        if not self.persist_path or not os.path.exists(self.persist_path):
            return
        try:
            with open(self.persist_path, encoding="utf-8") as handle:
                payload = json.load(handle)
            self.records = payload.get("records", {})
        except Exception:
            self.records = {}

    def _save(self) -> None:
        if not self.persist_path:
            return
        target = os.path.abspath(self.persist_path)
        os.makedirs(os.path.dirname(target), exist_ok=True)
        temporary = target + ".tmp"
        serializable: dict[str, dict[str, Any]] = {}
        for key, value in self.records.items():
            record = dict(value)
            record.pop("text", None)
            serializable[key] = record
        with open(temporary, "w", encoding="utf-8") as handle:
            json.dump(
                {"dimensions": self.dimensions, "records": serializable},
                handle,
                ensure_ascii=False,
            )
        os.replace(temporary, target)


class QdrantVectorIndex:
    def __init__(
        self,
        url: str,
        collection: str,
        dimensions: int,
        api_key: str = "",
        embedding=None,
    ):
        self.url = url
        self.collection = collection
        self.dimensions = dimensions
        self.api_key = api_key
        self.embedding = embedding or HashEmbedding(dimensions)
        self._client = None

    def _models(self):
        try:
            from qdrant_client import models
        except ImportError as exc:
            raise DependencyUnavailableError("qdrant-client 未安装") from exc
        return models

    def _get_client(self):
        if self._client is not None:
            return self._client
        try:
            from qdrant_client import QdrantClient
        except ImportError as exc:
            raise DependencyUnavailableError("qdrant-client 未安装") from exc
        self._client = QdrantClient(url=self.url, api_key=self.api_key or None)
        return self._client

    def ensure_ready(self) -> None:
        models = self._models()
        client = self._get_client()
        if not client.collection_exists(self.collection):
            client.create_collection(
                collection_name=self.collection,
                vectors_config={
                    "dense": models.VectorParams(
                        size=self.dimensions,
                        distance=models.Distance.COSINE,
                    )
                },
                sparse_vectors_config={"sparse": models.SparseVectorParams()},
            )
        for field_name in (
            "workspace_id",
            "kb_id",
            "document_version_id",
            "index_version_id",
        ):
            try:
                client.create_payload_index(
                    collection_name=self.collection,
                    field_name=field_name,
                    field_schema=models.PayloadSchemaType.KEYWORD,
                )
            except Exception:
                # Existing indexes or server versions may not need to create it again.
                pass

    def health(self) -> bool:
        try:
            return bool(self._get_client().collection_exists(self.collection))
        except Exception:
            return False

    def upsert(self, index_version_id: str, records: Sequence[dict[str, Any]]) -> None:
        models = self._models()
        points: list[Any] = []
        for record in records:
            sparse = sparse_vector(record["text"])
            points.append(
                models.PointStruct(
                    id=_point_id(index_version_id, record["chunk_id"]),
                    vector={
                        "dense": record["dense_vector"],
                        "sparse": models.SparseVector(
                            indices=list(sparse.keys()),
                            values=list(sparse.values()),
                        ),
                    },
                    payload={
                        "workspace_id": record["workspace_id"],
                        "kb_id": record["kb_id"],
                        "document_id": record["document_id"],
                        "document_version_id": record["document_version_id"],
                        "index_version_id": index_version_id,
                        "chunk_id": record["chunk_id"],
                    },
                )
            )
        for start in range(0, len(points), 128):
            self._get_client().upsert(
                collection_name=self.collection,
                points=points[start : start + 128],
                wait=True,
            )

    def delete_index(self, index_version_id: str) -> None:
        models = self._models()
        self._get_client().delete(
            collection_name=self.collection,
            points_selector=models.FilterSelector(
                filter=models.Filter(
                    must=[
                        models.FieldCondition(
                            key="index_version_id",
                            match=models.MatchValue(value=index_version_id),
                        )
                    ]
                )
            ),
            wait=True,
        )

    def search_dense(
        self,
        query: str,
        index_version_ids: Sequence[str],
        document_version_ids: Sequence[str],
        limit: int = 30,
        embedding=None,
    ) -> list[dict[str, Any]]:
        models = self._models()
        if not index_version_ids or not document_version_ids:
            return []
        embedder = embedding or self.embedding
        dense = embedder.embed_query(query)
        query_filter = models.Filter(
            must=[
                models.FieldCondition(
                    key="index_version_id",
                    match=models.MatchAny(any=list(index_version_ids)),
                ),
                models.FieldCondition(
                    key="document_version_id",
                    match=models.MatchAny(any=list(document_version_ids)),
                ),
            ]
        )
        response = self._get_client().query_points(
            collection_name=self.collection,
            query=dense,
            using="dense",
            query_filter=query_filter,
            limit=limit,
            with_payload=True,
        )
        return [
            {
                "chunk_id": str(point.payload.get("chunk_id", point.id)),
                "score": float(point.score or 0.0),
            }
            for point in response.points
        ]


    def search_vector(
        self,
        query_vector: Sequence[float],
        index_version_ids: Sequence[str],
        document_version_ids: Sequence[str],
        limit: int = 30,
    ) -> list[dict[str, Any]]:
        models = self._models()
        if not index_version_ids or not document_version_ids:
            return []
        query_filter = models.Filter(must=[
            models.FieldCondition(key="index_version_id", match=models.MatchAny(any=list(index_version_ids))),
            models.FieldCondition(key="document_version_id", match=models.MatchAny(any=list(document_version_ids))),
        ])
        response = self._get_client().query_points(
            collection_name=self.collection, query=list(query_vector), using="dense",
            query_filter=query_filter, limit=limit, with_payload=True,
        )
        return [
            {"chunk_id": str(point.payload.get("chunk_id", point.id)), "score": float(point.score or 0.0)}
            for point in response.points
        ]

    def search(
        self,
        query: str,
        index_version_ids: Sequence[str],
        document_version_ids: Sequence[str],
        limit: int = 30,
    ) -> list[dict[str, Any]]:
        models = self._models()
        if not index_version_ids or not document_version_ids:
            return []
        sparse = sparse_vector(query)
        dense = self.embedding.embed_query(query)
        query_filter = models.Filter(
            must=[
                models.FieldCondition(
                    key="index_version_id",
                    match=models.MatchAny(any=list(index_version_ids)),
                ),
                models.FieldCondition(
                    key="document_version_id",
                    match=models.MatchAny(any=list(document_version_ids)),
                ),
            ]
        )
        response = self._get_client().query_points(
            collection_name=self.collection,
            prefetch=[
                models.Prefetch(
                    query=models.SparseVector(
                        indices=list(sparse.keys()),
                        values=list(sparse.values()),
                    ),
                    using="sparse",
                    limit=max(limit * 3, 30),
                    filter=query_filter,
                ),
                models.Prefetch(
                    query=dense,
                    using="dense",
                    limit=max(limit * 3, 30),
                    filter=query_filter,
                ),
            ],
            query=models.FusionQuery(fusion=models.Fusion.RRF),
            limit=limit,
            with_payload=True,
        )
        return [
            {
                "chunk_id": str(point.payload.get("chunk_id", point.id)),
                "score": float(point.score or 0.0),
            }
            for point in response.points
        ]


def create_vector_index(settings, embedding=None) -> MemoryVectorIndex | QdrantVectorIndex:
    if settings.vector_backend.lower() == "qdrant":
        return QdrantVectorIndex(
            url=settings.qdrant_url,
            collection=settings.qdrant_collection,
            dimensions=settings.embedding_dimensions,
            api_key=getattr(settings, "qdrant_api_key", ""),
            embedding=embedding,
        )
    index = MemoryVectorIndex(
        dimensions=settings.embedding_dimensions,
        persist_path=settings.memory_vector_path,
    )
    if embedding is not None:
        index.embedding = embedding
    return index

class VectorStoreAdapter:
    def __init__(self, index):
        self.index = index

    def upsert(self, index_version_id, records):
        self.index.upsert(index_version_id, records)

    def delete_index(self, index_version_id):
        self.index.delete_index(index_version_id)

    def search(self, query_vector, scope, limit=30):
        return self.index.search_vector(
            query_vector, scope.index_version_ids, scope.document_version_ids, limit,
        )

    def health(self):
        return bool(self.index.health())

def vector_count(index, index_version_id: str) -> int:
    if isinstance(index, MemoryVectorIndex):
        return sum(1 for item in index.records.values() if item.get("index_version_id") == index_version_id)
    models = index._models()
    result = index._get_client().count(
        collection_name=index.collection,
        count_filter=models.Filter(must=[models.FieldCondition(
            key="index_version_id", match=models.MatchValue(value=index_version_id),
        )]),
        exact=True,
    )
    return int(result.count)
