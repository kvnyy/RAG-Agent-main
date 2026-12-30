"""Evidence records shared by the three research modules."""

from dataclasses import dataclass
from enum import StrEnum
from hashlib import sha256


class Role(StrEnum):
    CODE = "code"
    REQUIREMENT = "requirement"
    PROTOCOL = "protocol"
    DOC = "doc"
    RUNTIME = "runtime"
    WIKI = "wiki"


@dataclass(frozen=True, slots=True)
class Evidence:
    snapshot: str
    source_id: str
    path: str
    role: Role
    revision: str
    release: str | None
    unit: str
    start: int
    end: int
    text: str
    symbol: str = ""
    section: str = ""
    conditions: tuple[str, ...] = ()
    locator_kind: str = "lines"

    @property
    def coordinate(self) -> tuple:
        return (self.snapshot, self.source_id, self.path, self.unit, self.start, self.end)

    @property
    def id(self) -> str:
        return "E-" + sha256(repr((self.coordinate, self.revision, self.text)).encode()).hexdigest()[:20]

    def record(self, *, include_text: bool = True) -> dict:
        result = {"id": self.id, "snapshot": self.snapshot, "source_id": self.source_id,
                  "role": self.role, "path": self.path, "revision": self.revision, "release": self.release,
                  "unit": self.unit, "start": self.start, "end": self.end, "symbol": self.symbol,
                  "section": self.section, "conditions": self.conditions, "locator_kind": self.locator_kind}
        if include_text:
            result["text"] = self.text
        return result

    def matches_range(self, start: int, end: int) -> bool:
        return self.start <= start <= end <= self.end
