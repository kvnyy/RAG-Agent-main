from __future__ import annotations

from typing import Any, Sequence

from ..domain.models import DocumentStatus, Evidence
from ..domain.ports import Bm25IndexPort, RepositoryPort
from .contracts import AdaptiveRagLanguageModelPort


class DomainBm25Retriever:
    def __init__(self, repository: RepositoryPort, index: Bm25IndexPort):
        self.repository = repository
        self.index = index

    def search(self, question: str, scope: Any, workspace_id: str, top_k: int = 10) -> list[Evidence]:
        index_ids: list[str] = []
        allowed_versions: list[str] = []
        for kb_id in scope.all_kb_ids():
            kb = self.repository.get_knowledge_base(kb_id, workspace_id)
            if kb is None or not kb.active_index_version_id:
                continue
            index_ids.append(kb.active_index_version_id)
            for document in self.repository.list_documents(kb_id, workspace_id):
                if document.status != DocumentStatus.READY:
                    continue
                if scope.document_ids and document.id not in scope.document_ids:
                    continue
                if scope.tags and not set(scope.tags).intersection(document.metadata.get("tags", [])):
                    continue
                if document.current_version_id:
                    allowed_versions.append(document.current_version_id)
        hits = self.index.search(question, index_ids, allowed_versions, limit=top_k)
        chunks = self.repository.get_chunks([hit["chunk_id"] for hit in hits])
        evidence: list[Evidence] = []
        for hit in hits:
            chunk = chunks.get(hit["chunk_id"])
            if chunk is None:
                continue
            document = self.repository.get_document(chunk.document_id, workspace_id)
            if document is None:
                continue
            evidence.append(
                Evidence(
                    chunk_id=chunk.id,
                    document_id=chunk.document_id,
                    document_version_id=chunk.document_version_id,
                    document_name=document.filename,
                    text=chunk.text,
                    score=float(hit["score"]),
                    page=chunk.page,
                    section=chunk.section,
                    metadata={**chunk.metadata, "bm25_score": float(hit["score"])},
                )
            )
        return evidence


class ApiEntailmentJudge:
    """NLI-compatible three-way judge using the configured generation API."""

    def __init__(self, model: AdaptiveRagLanguageModelPort):
        self.model = model

    def classify(self, premise: str, hypothesis: str) -> str:
        output = self.model.generate(
            [f"Premise: {premise}\nHypothesis: {hypothesis}\nLabel:"],
            system_prompt=(
                "Classify whether the premise entails the hypothesis. "
                "Output exactly one label: Entailment, Neutral, or Contradiction."
            ),
            max_new_tokens=8,
            temperature=0.0,
        )
        value = output.text[0].strip().lower() if output.text else ""
        if "entailment" in value and "not" not in value:
            return "Entailment"
        if "contradiction" in value:
            return "Contradiction"
        return "Neutral"


class TransformerCrossEncoder:
    """Optional local cross-encoder; loaded lazily only for Tree requests."""

    def __init__(self, model_path: str, device: str = "cpu", max_length: int = 512):
        self.model_path = model_path
        self.device = device
        self.max_length = max_length
        self._tokenizer = None
        self._model = None

    def _load(self) -> None:
        if self._model is not None:
            return
        try:
            import torch
            from transformers import AutoModelForSequenceClassification, AutoTokenizer
        except ImportError as exc:
            raise RuntimeError("Tree cross-encoder requires torch and transformers") from exc
        self._torch = torch
        self._tokenizer = AutoTokenizer.from_pretrained(self.model_path)
        self._model = AutoModelForSequenceClassification.from_pretrained(self.model_path).to(self.device).eval()

    def score(self, query: str, texts: Sequence[str]) -> list[float]:
        if not texts:
            return []
        self._load()
        pairs = [[query, text] for text in texts]
        with self._torch.no_grad():
            inputs = self._tokenizer(
                pairs, padding=True, truncation=True, max_length=self.max_length, return_tensors="pt"
            ).to(self.device)
            logits = self._model(**inputs, return_dict=True).logits.view(-1).float().cpu()
        return [float(item) for item in logits]

