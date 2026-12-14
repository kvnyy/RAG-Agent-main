from __future__ import annotations

import hashlib
import math
import re
from collections.abc import Sequence

from ..domain.errors import DependencyUnavailableError

TOKEN_RE = re.compile(r"[\u4e00-\u9fff]|[A-Za-z0-9_]+")


def lexical_tokens(text: str) -> list[str]:
    try:
        import jieba

        words = [word.strip().lower() for word in jieba.cut(text) if word.strip()]
        return words or TOKEN_RE.findall(text.lower())
    except ImportError:
        return TOKEN_RE.findall(text.lower())


class HashEmbedding:
    def __init__(self, dimensions: int = 384):
        self.dimensions = dimensions

    def _embed(self, text: str) -> list[float]:
        vector = [0.0] * self.dimensions
        tokens = lexical_tokens(text)
        for token in tokens:
            digest = hashlib.blake2b(token.encode("utf-8"), digest_size=16).digest()
            index = int.from_bytes(digest[:8], "little") % self.dimensions
            sign = 1.0 if digest[8] & 1 else -1.0
            vector[index] += sign
        norm = math.sqrt(sum(value * value for value in vector)) or 1.0
        return [value / norm for value in vector]

    def embed_texts(self, texts: Sequence[str]) -> list[list[float]]:
        return [self._embed(text) for text in texts]

    def embed_query(self, query: str) -> list[float]:
        return self._embed(query)


class SentenceTransformerEmbedding:
    def __init__(self, model_name: str, dimensions: int = 0):
        try:
            from sentence_transformers import SentenceTransformer
        except ImportError as exc:
            raise DependencyUnavailableError("sentence-transformers 未安装") from exc
        self._model = SentenceTransformer(model_name)
        self.dimensions = dimensions or int(self._model.get_sentence_embedding_dimension())

    def embed_texts(self, texts: Sequence[str]) -> list[list[float]]:
        return self._model.encode(list(texts), convert_to_numpy=True).tolist()

    def embed_query(self, query: str) -> list[float]:
        return self.embed_texts([query])[0]


class OpenAIEmbedding:
    def __init__(self, api_key: str, base_url: str | None, model: str, dimensions: int = 0):
        try:
            from openai import OpenAI
        except ImportError as exc:
            raise DependencyUnavailableError("openai 客户端未安装") from exc
        self._client = OpenAI(api_key=api_key, base_url=base_url)
        self.model = model
        self.dimensions = dimensions

    def embed_texts(self, texts: Sequence[str]) -> list[list[float]]:
        if not texts:
            return []
        response = self._client.embeddings.create(model=self.model, input=list(texts))
        vectors = [item.embedding for item in sorted(response.data, key=lambda item: item.index)]
        if vectors and not self.dimensions:
            self.dimensions = len(vectors[0])
        invalid = [len(vector) for vector in vectors if len(vector) != self.dimensions]
        if invalid:
            raise ValueError(
                f"Embedding 维度不匹配：配置为 {self.dimensions}，服务返回 {invalid[0]}。"
                "请修正维度或更换模型后重新构建索引。"
            )
        return vectors

    def embed_query(self, query: str) -> list[float]:
        return self.embed_texts([query])[0]


def sparse_vector(text: str) -> dict[int, float]:
    counts: dict[int, float] = {}
    for token in lexical_tokens(text):
        digest = hashlib.blake2b(token.encode("utf-8"), digest_size=8).digest()
        index = int.from_bytes(digest[:4], "little")
        counts[index] = counts.get(index, 0.0) + 1.0
    length = math.sqrt(sum(value * value for value in counts.values())) or 1.0
    return {index: value / length for index, value in counts.items()}


class LexicalReranker:
    def score(self, query: str, texts: Sequence[str]) -> list[float]:
        query_terms = set(lexical_tokens(query))
        if not query_terms:
            return [0.0 for _ in texts]
        scores: list[float] = []
        for text in texts:
            text_terms = set(lexical_tokens(text))
            overlap = len(query_terms & text_terms) / len(query_terms)
            exact = 0.1 if query.strip() and query.strip() in text else 0.0
            scores.append(overlap + exact)
        return scores

class EmbeddingAdapter:
    def __init__(self, embedding, *, model_id: str = ""):
        self.embedding = embedding
        self.model_id = model_id or getattr(embedding, "model", embedding.__class__.__name__)
        self.dimensions = int(embedding.dimensions)

    def embed_texts(self, texts):
        vectors = self.embedding.embed_texts(texts)
        invalid = [len(vector) for vector in vectors if len(vector) != self.dimensions]
        if invalid:
            raise ValueError(f"Embedding dimension mismatch: expected {self.dimensions}, got {invalid[0]}")
        return vectors

    def embed_query(self, query):
        vector = self.embedding.embed_query(query)
        if len(vector) != self.dimensions:
            raise ValueError(f"Embedding dimension mismatch: expected {self.dimensions}, got {len(vector)}")
        return vector


class RerankerAdapter:
    def __init__(self, reranker, *, model_id: str = "", production: bool = False):
        if production and isinstance(reranker, LexicalReranker):
            raise ValueError("Lexical development fallback cannot replace a production CrossEncoder")
        self.reranker = reranker
        self.model_id = model_id or reranker.__class__.__name__
        self.score_semantics = "higher_is_more_relevant"

    def score(self, query, texts):
        scores = list(self.reranker.score(query, texts))
        if len(scores) != len(texts):
            raise ValueError("Reranker score count differs from text count")
        return [float(score) for score in scores]
