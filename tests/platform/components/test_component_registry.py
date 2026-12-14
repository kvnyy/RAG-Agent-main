from __future__ import annotations

import pytest

from backend.app.bootstrap.component_registry import ComponentRegistry
from backend.app.rag.contracts.base import ContractError
from backend.app.rag.contracts.components import ComponentDescriptor


def descriptor(name="fake", kind="parser"):
    return ComponentDescriptor(
        kind=kind, name=name, contract_version="1.0", version="1.0",
        config_schema={"type": "object", "properties": {"strict": {"type": "boolean"}}, "additionalProperties": False},
    )


def test_registry_resolves_by_kind_name_and_validates_config():
    registry = ComponentRegistry()
    registry.register(descriptor(), lambda config: config)
    assert registry.resolve("parser", "fake", {"strict": True}) == {"strict": True}
    with pytest.raises(ContractError, match="Unknown"):
        registry.resolve("retriever", "fake")
    with pytest.raises(ContractError, match="contract_version"):
        registry.register(ComponentDescriptor("parser", "bad", "2.0", "1.0"), lambda config: config)
    with pytest.raises(ContractError, match="Unknown configuration"):
        registry.resolve("parser", "fake", {"typo": True})
