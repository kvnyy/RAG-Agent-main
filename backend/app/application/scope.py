from __future__ import annotations

from ..domain.errors import ConflictError, NotFoundError
from ..domain.models import DocumentStatus, RunScope, WorkspaceContext
from ..rag.contracts.retrieval import QueryContext, ResolvedScope


class ScopeResolver:
    """The single Application-owned authorization and active-index scope resolver."""

    def __init__(self, repository):
        self.repository = repository

    def resolve(self, context: WorkspaceContext, query: QueryContext) -> ResolvedScope:
        if query.workspace_id != context.workspace_id or query.user_id != context.user_id:
            raise ConflictError("Query identity must come from the authenticated server context")
        kb_ids = query.knowledge_base_ids
        index_ids = []
        version_ids = []
        allowed_document_ids = []
        for kb_id in kb_ids:
            kb = self.repository.get_knowledge_base(kb_id, context.workspace_id)
            if kb is None:
                raise NotFoundError(f"知识库不存在: {kb_id}")
            if not kb.active_index_version_id:
                raise ConflictError(f"知识库尚未建立可用索引: {kb.name}")
            index_ids.append(kb.active_index_version_id)
            for document in self.repository.list_documents(kb_id, context.workspace_id):
                if document.status != DocumentStatus.READY or document.deleted_at is not None:
                    continue
                if not document.current_version_id:
                    continue
                if query.document_ids and document.id not in query.document_ids:
                    continue
                if query.tags and not set(query.tags).intersection(document.metadata.get("tags", [])):
                    continue
                version_ids.append(document.current_version_id)
                allowed_document_ids.append(document.id)
        if query.document_ids and not set(query.document_ids).issubset(allowed_document_ids):
            raise ConflictError("选择的文档尚未完成解析或不属于当前问答范围")
        return ResolvedScope(
            workspace_id=context.workspace_id, user_id=context.user_id,
            index_version_ids=tuple(dict.fromkeys(index_ids)),
            document_version_ids=tuple(dict.fromkeys(version_ids)),
            knowledge_base_ids=tuple(kb_ids), document_ids=tuple(allowed_document_ids), tags=query.tags,
        )

    def resolve_run(self, context: WorkspaceContext, scope: RunScope, question: str = "scope") -> ResolvedScope:
        query = QueryContext(
            question=question, workspace_id=context.workspace_id, user_id=context.user_id,
            knowledge_base_ids=tuple(scope.all_kb_ids()), document_ids=tuple(scope.document_ids),
            tags=tuple(scope.tags),
        )
        return self.resolve(context, query)
