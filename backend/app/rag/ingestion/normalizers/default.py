from __future__ import annotations

from ...contracts.documents import CanonicalDocument


class DefaultDocumentNormalizer:
    def normalize(self, parsed, metadata, document_version_id: str) -> CanonicalDocument:
        return CanonicalDocument.create(
            document_version_id=document_version_id,
            blocks=parsed.blocks,
            metadata=metadata,
            parser_name=parsed.parser_name,
            parser_version=parsed.parser_version,
            warnings=parsed.warnings,
        )
