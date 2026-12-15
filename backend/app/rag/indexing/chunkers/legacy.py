from __future__ import annotations

from collections.abc import Mapping
from typing import Any

from ...contracts.base import ContractError, stable_hash
from ...contracts.indexing import ChunkDraft


class LegacyChunker:
    def chunk(self, document, config: Mapping[str, Any]) -> tuple[ChunkDraft, ...]:
        chunk_size = max(100, int(config.get("chunk_size", config.get("max_chars", 800))))
        overlap = max(0, min(int(config.get("chunk_overlap", config.get("overlap", 100))), chunk_size // 2))
        if config.get("allow_multiple_configurations") and not config.get("index_ownership_enabled"):
            raise ContractError("Multiple chunk configurations require index_version ownership")
        chunks: list[ChunkDraft] = []
        chunker_hash = stable_hash(dict(config))
        for block in document.blocks:
            text = block.text.strip()
            start = 0
            while start < len(text):
                end = min(len(text), start + chunk_size)
                if end < len(text):
                    boundary = max(text.rfind("\n", start, end), text.rfind("。", start, end))
                    if boundary > start + chunk_size // 2:
                        end = boundary + 1
                value = text[start:end].strip()
                if value:
                    chunks.append(ChunkDraft.create(
                        document.document_version_id, len(chunks), value,
                        page=block.page, section=block.section,
                        source_location=block.source_location,
                        metadata={**dict(block.metadata), **dict(block.source_location), "chunker_hash": chunker_hash},
                    ))
                if end >= len(text):
                    break
                start = max(start + 1, end - overlap)
        return tuple(chunks)
