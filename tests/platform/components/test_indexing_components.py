from __future__ import annotations

import pytest

from backend.app.rag.contracts.base import ContractError
from backend.app.rag.contracts.indexing import ArtifactHandle, IndexInput, Manifest


def test_embedding_and_manifest_contract_rejects_dimension_and_count_errors():
    index_input = IndexInput.create(("ver",), {"ver": "a" * 64}, {"embedding_dimensions": 2})
    manifest = Manifest(
        "idx", index_input, ("chk",), {"chk": "b" * 64},
        (ArtifactHandle("vector", "idx", 1, dimensions=2), ArtifactHandle("lexical", "idx", 2)),
        "c" * 64,
    )
    with pytest.raises(ContractError, match="count"):
        manifest.validate()
    invalid = Manifest(
        "idx", index_input, ("chk",), {"chk": "b" * 64},
        (ArtifactHandle("vector", "idx", 1, dimensions=0),), "c" * 64,
    )
    with pytest.raises(ContractError, match="dimensions"):
        invalid.validate()


def test_embedding_port_fake_preserves_batch_order():
    class Embedding:
        dimensions = 2
        model_id = "fake"
        def embed_texts(self, texts):
            return [[float(len(text)), float(index)] for index, text in enumerate(texts)]
        def embed_query(self, query):
            return [float(len(query)), 0.0]
    embedding = Embedding()
    assert embedding.embed_texts(["a", "abcd"]) == [[1.0, 0.0], [4.0, 1.0]]
