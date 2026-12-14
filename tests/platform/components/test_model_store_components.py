from __future__ import annotations

from backend.app.infrastructure.bm25 import PersistentBm25Index
from backend.app.infrastructure.embeddings import (
    EmbeddingAdapter,
    HashEmbedding,
    LexicalReranker,
    RerankerAdapter,
)
from backend.app.infrastructure.storage import LocalObjectStorage
from backend.app.infrastructure.vector import MemoryVectorIndex, VectorStoreAdapter
from backend.app.rag.contracts.retrieval import IndexFilter


def test_model_and_object_store_adapters(tmp_path):
    embedding = EmbeddingAdapter(HashEmbedding(8), model_id="hash-8")
    assert embedding.dimensions == 8
    assert len(embedding.embed_texts(["a", "b"])) == 2
    reranker = RerankerAdapter(LexicalReranker())
    assert len(reranker.score("保修", ["保修两年", "无关"])) == 2
    storage = LocalObjectStorage(str(tmp_path / "objects"))
    storage.put("ws/doc", b"data")
    assert storage.get("ws/doc") == b"data"
    assert storage.ping()


def test_vector_and_lexical_stores_apply_structured_filters(tmp_path):
    vector = MemoryVectorIndex(4, str(tmp_path / "vectors.json"))
    vector.ensure_ready()
    embedding = HashEmbedding(4)
    vector.upsert("idx", [{"chunk_id": "chk", "document_version_id": "ver", "text": "保修两年", "dense_vector": embedding.embed_query("保修两年")}])
    adapter = VectorStoreAdapter(vector)
    allowed = IndexFilter("ws", ("idx",), ("ver",))
    denied = IndexFilter("ws", ("idx",), ("other",))
    assert adapter.search(embedding.embed_query("保修"), allowed)[0]["chunk_id"] == "chk"
    assert adapter.search(embedding.embed_query("保修"), denied) == []
    lexical = PersistentBm25Index(str(tmp_path / "bm25.json"))
    lexical.replace_index("idx", [{"chunk_id": "chk", "document_version_id": "ver", "text": "保修两年"}])
    assert lexical.search("保修", allowed.index_version_ids, allowed.document_version_ids)
    assert lexical.search("保修", allowed.index_version_ids, denied.document_version_ids) == []
