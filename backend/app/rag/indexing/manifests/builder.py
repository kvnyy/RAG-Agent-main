from __future__ import annotations

from ...contracts.base import stable_hash
from ...contracts.indexing import Manifest


class ManifestBuilder:
    def build(self, index_version_id: str, index_input: IndexInput, chunks, artifacts) -> Manifest:
        manifest = Manifest(
            index_version_id=index_version_id,
            index_input=index_input,
            chunk_ids=tuple(chunk.id for chunk in chunks),
            chunk_hashes={chunk.id: chunk.draft.chunk_hash for chunk in chunks},
            artifacts=tuple(artifacts),
            config_hash=stable_hash({"input": index_input.input_hash, "profile": index_input.profile}),
        )
        manifest.validate()
        return manifest


# Imported only for a type annotation after the class definition to keep runtime dependencies minimal.
from ...contracts.indexing import IndexInput  # noqa: E402
