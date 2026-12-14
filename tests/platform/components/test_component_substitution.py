from __future__ import annotations

from fastapi.testclient import TestClient

from backend.app.rag.contracts.components import ComponentDescriptor
from backend.app.rag.contracts.documents import DocumentBlock, ParsedDocument
from backend.app.rag.contracts.generation import RawGeneration


def test_application_registry_substitutes_unrelated_components(platform_client: TestClient):
    registry = platform_client.app.state.container.components
    original_kinds = {(item.kind, item.name) for item in registry.describe()}

    class FakeParser:
        def parse(self, document):
            return ParsedDocument("fake", "1", (DocumentBlock(0, document.data.decode()),))

    class FakeRetriever:
        def retrieve(self, plan):
            return ()

    class FakeChat:
        model_id = "fake-chat"
        capabilities = frozenset({"stream"})
        def generate(self, request):
            return RawGeneration("fake", self.model_id)
        def generate_stream(self, request, cancel=None):
            yield "fake"
        def health(self):
            return True

    registry.register(ComponentDescriptor("parser", "legacy", "1.0", "fake"), lambda _config: FakeParser(), replace=True)
    registry.register(ComponentDescriptor("retriever", "fake", "1.0", "1.0"), lambda _config: FakeRetriever())
    registry.register(ComponentDescriptor("chat_model", "default", "1.0", "fake"), lambda _config: FakeChat(), replace=True)
    assert registry.resolve("parser", "legacy").parse(type("Raw", (), {"data": b"ok"})()).text == "ok"
    assert registry.resolve("retriever", "fake").retrieve(None) == ()
    assert registry.resolve("chat_model", "default").generate(None).text == "fake"
    assert ("reader", "object_store") in original_kinds
    assert ("vector_store", "default") in original_kinds
