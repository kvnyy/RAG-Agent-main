from __future__ import annotations

from collections.abc import Callable
from copy import deepcopy
from typing import Any

from ..rag.contracts.base import ContractError
from ..rag.contracts.components import ComponentDescriptor

SUPPORTED_CONTRACT_VERSION = "1.0"


def _validate_config(config: dict[str, Any], schema: dict[str, Any]) -> None:
    missing = [key for key in schema.get("required", []) if key not in config]
    if missing:
        raise ContractError(f"Missing required configuration: {missing}", code="configuration_invalid")
    properties = schema.get("properties", {})
    if schema.get("additionalProperties") is False:
        unknown = sorted(set(config) - set(properties))
        if unknown:
            raise ContractError(f"Unknown configuration fields: {unknown}", code="configuration_invalid")
    expected_types = {
        "string": str, "integer": int, "number": (int, float), "boolean": bool,
        "object": dict, "array": list,
    }
    for key, definition in properties.items():
        if key not in config or "type" not in definition:
            continue
        value = config[key]
        expected = definition["type"]
        python_type = expected_types.get(expected)
        if python_type is not None and (
            not isinstance(value, python_type)
            or (expected in {"integer", "number"} and isinstance(value, bool))
        ):
            raise ContractError(f"Configuration {key} must be {expected}", code="configuration_invalid")


class ComponentRegistry:
    def __init__(self) -> None:
        self._entries: dict[tuple[str, str], tuple[ComponentDescriptor, Callable[[dict[str, Any]], Any]]] = {}

    def register(
        self,
        descriptor: ComponentDescriptor,
        factory: Callable[[dict[str, Any]], Any],
        *,
        replace: bool = False,
    ) -> None:
        if descriptor.contract_version != SUPPORTED_CONTRACT_VERSION:
            raise ContractError(
                f"Unsupported component contract_version: {descriptor.contract_version}",
                code="contract_version_incompatible",
            )
        key = (descriptor.kind, descriptor.name)
        if key in self._entries and not replace:
            raise ContractError(f"Component already registered: {key}", code="component_duplicate")
        self._entries[key] = (descriptor, factory)

    def resolve(self, kind: str, name: str, config: dict[str, Any] | None = None) -> Any:
        key = (kind, name)
        if key not in self._entries:
            raise ContractError(f"Unknown component: {kind}/{name}", code="component_unknown")
        descriptor, factory = self._entries[key]
        resolved = deepcopy(config or {})
        _validate_config(resolved, dict(descriptor.config_schema))
        return factory(resolved)

    def describe(self) -> list[ComponentDescriptor]:
        return sorted((entry[0] for entry in self._entries.values()), key=lambda item: (item.kind, item.name))
