from __future__ import annotations

import hashlib
from dataclasses import dataclass

from ...contracts.base import ContractError, stable_hash
from ...contracts.indexing import ArtifactHandle, IndexChunk


@dataclass(frozen=True, slots=True)
class IndexWriteResult:
    chunks: tuple[IndexChunk, ...]
    artifacts: tuple[ArtifactHandle, ...]


class CompositeIndexWriter:
    def __init__(self, vector_store, lexical_store, embedding, *, batch_size: int = 64):
        self.vector_store = vector_store
        self.lexical_store = lexical_store
        self.embedding = embedding
        self.batch_size = batch_size

    def write(self, index_version_id: str, chunks, documents):
        del documents
        indexed = tuple(IndexChunk(
            id=stable_hash({
                "index_version_id": index_version_id,
                "document_version_id": chunk.document_version_id,
                "chunker_hash": chunk.metadata.get("chunker_hash", ""),
                "ordinal": chunk.ordinal,
                "text_hash": hashlib.sha256(chunk.text.encode("utf-8")).hexdigest(),
            }),
            index_version_id=index_version_id,
            draft=chunk,
        ) for chunk in chunks)
        vectors: list[list[float]] = []
        texts = [chunk.draft.text for chunk in indexed]
        for start in range(0, len(texts), self.batch_size):
            vectors.extend(self.embedding.embed_texts(texts[start:start + self.batch_size]))
        if len(vectors) != len(indexed):
            raise ContractError("Embedding count differs from chunk count")
        records = []
        for chunk, vector in zip(indexed, vectors, strict=True):
            if len(vector) != self.embedding.dimensions:
                raise ContractError("Embedding dimension mismatch")
            draft = chunk.draft
            metadata = dict(draft.metadata)
            records.append({
                "chunk_id": chunk.id,
                "workspace_id": metadata.get("workspace_id", ""),
                "kb_id": metadata.get("kb_id", ""),
                "document_id": metadata.get("document_id", ""),
                "document_version_id": draft.document_version_id,
                "text": draft.text,
                "dense_vector": vector,
                "chunk_hash": draft.chunk_hash,
                "ordinal": draft.ordinal,
            })
        self.vector_store.upsert(index_version_id, records)
        self.lexical_store.replace_index(index_version_id, records)
        artifacts = (
            ArtifactHandle("vector", index_version_id, len(records), self.embedding.model_id, self.embedding.dimensions),
            ArtifactHandle("lexical", index_version_id, len(records)),
        )
        return indexed, artifacts
