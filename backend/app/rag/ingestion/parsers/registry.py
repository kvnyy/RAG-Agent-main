from __future__ import annotations

from pathlib import PurePath

from ...contracts.base import ContractError
from ...contracts.documents import ParsedDocument, RawDocument


class ParserRegistry:
    def __init__(self) -> None:
        self._parsers: dict[str, object] = {}
        self._extensions: dict[str, object] = {}
        self._mime_types: dict[str, object] = {}

    def register(
        self, parser, *, name: str = "", extensions: set[str] | None = None, mime_types: set[str] | None = None
    ) -> None:
        parser_name = name or parser.__class__.__name__
        self._parsers[parser_name] = parser
        for extension in extensions or set():
            self._extensions[extension.lower()] = parser
        for mime_type in mime_types or set():
            self._mime_types[mime_type.lower()] = parser

    def parse(self, document: RawDocument, parser_name: str = "") -> ParsedDocument:
        if parser_name:
            parser = self._parsers.get(parser_name)
        else:
            parser = self._mime_types.get(document.mime_type.lower())
            parser = parser or self._extensions.get(PurePath(document.filename).suffix.lower())
        if parser is None:
            raise ContractError(
                f"Unsupported document format: {document.mime_type}/{document.filename}",
                code="unsupported_format",
            )
        return parser.parse(document)
