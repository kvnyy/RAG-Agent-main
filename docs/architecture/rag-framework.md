# RAG Framework 架构

## 分层与依赖

`api → application → rag/contracts`；`infrastructure` 实现 Domain/Application/RAG 端口，`bootstrap` 仅在组合根装配实现。`domain` 与 `rag` 不依赖 FastAPI、SQLAlchemy、具体 SDK、Application 或 Infrastructure。架构规则由 `lint-imports backend/pyproject.toml` 强制执行。

```text
API / SSE
   ↓
Application：权限、ResolvedScope、事务、Outbox、Job、激活指针
   ↓
WorkflowRuntime
   ├─ StandardWorkflow
   └─ AdaptiveWorkflow（direct / single-hop / tree）
   ↓
四条独立 Pipeline + 模型/存储端口
   ↓
Infrastructure adapters：Repository、Object Storage、BM25、Memory/Qdrant、模型 SDK
```

实际 RAG 目录为 `backend/app/rag/{contracts,ingestion,indexing,retrieval,generation,workflows}`；不是微服务，也不依赖通用 DAG、Kafka 或 LangGraph。

## 四条 Pipeline

| Pipeline | 目录 | 输入 → 输出 | 主要组件 |
|---|---|---|---|
| Ingestion | `rag/ingestion` | SourceReference → CanonicalDocument | Reader、ParserRegistry、MetadataExtractor、Normalizer |
| Indexing | `rag/indexing` | IndexInput + CanonicalDocument → IndexChunk + Manifest | Chunker、Enricher、CompositeIndexWriter、ManifestBuilder |
| Retrieval | `rag/retrieval` | QueryContext + ResolvedScope → EvidenceSet | PreProcessor、Dense/Lexical Retriever、PostProcessor |
| Generation | `rag/generation` | EvidenceSet + History → GenerationResult + Citation | ContextBuilder、PromptBuilder、Generator、Parser、CitationValidator |

Application 负责业务状态机和持久化边界：Ingestion 的 READY 只代表规范文档可用；Index 只有完整向量、BM25、数据库 Chunk 与 Manifest 一致后才 READY，随后原子切换 ACTIVE；Citation 只能来自实际生成上下文中的证据。

## Workflow 组合

Standard 固定执行一次 RetrievalPipeline 和一次 GenerationPipeline。Adaptive 在其上增加维度预测、路由、树检索和预算控制：direct 不检索且 Citation 为空；single-hop 复用 Standard 的检索/生成组件；multi-hop 记录路径与证据，终态引用不从废弃候选补选。两者由 `WorkflowCatalog` 注册，`ChatService` 不直接构造执行器或具体插件。

## Chunk 演进

- **Phase A（Legacy，默认）**：`chunks.index_version_id IS NULL`，DocumentVersion 共享 Chunk；旧索引保持可读，唯一键为 `(document_version_id, ordinal)`。
- **Phase B（显式 `index_ownership_enabled=true`）**：按 IndexVersion 冻结输入重新切块，Chunk/Vector/BM25/Manifest 隔离；ID 包含索引、文档版本、Chunker 配置哈希、ordinal 和文本哈希。多索引可同时保留，回滚不搬运数据。
- **Phase C（未启用）**：仅同一索引需要 main/QA/parent-child 多套 Chunk 或独立 ChunkSet 生命周期时才设计，见 `chunkset-decision.md`。

启用 Phase B 前必须完成副本迁移、Backfill、旧 Worker 排空；不能通过 Legacy 的 `replace_chunks()` 删除索引直属 Chunk。

## 存储职责

关系库是 Document/Chunk/Run/Config/Manifest/Outbox/JobExecution 的权威存储；Object Storage 保存原文与 CanonicalDocument；Vector Store 只做带 IndexVersion/DocumentVersion 过滤的相似度检索；BM25 只做词法检索。激活指针不属于任何检索存储。生产 Secret 由 Settings/ConfigService 的既有加密和解析机制处理，组件不读取环境变量。
