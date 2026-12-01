# 数据模型：模块化 RAG 后端

## 1. 设计原则

- 运行时 Pipeline 数据与持久化业务实体分开建模。
- 跨组件对象包含 `schema_version`；ID、来源、配置哈希和 Provenance 可追踪。
- CanonicalDocument 是逻辑契约，复用 DocumentVersion 与对象存储，不默认新增表。
- 支持多种索引切块前必须先建立 Chunk 的索引所有权；ChunkSet 不是默认前置表。

## 2. Pipeline 运行时实体

| 实体 | 核心内容 | 关键规则 |
|---|---|---|
| SourceReference | 上传引用、对象存储键、来源 URI | 由 Application 授权后传给 Reader |
| RawDocument | 来源、文件名、MIME、二进制流/读取句柄、大小、来源元数据 | Reader 不解析格式；大文件优先流式并释放资源 |
| ParsedDocument | Parser 名称/版本、DocumentBlock[]、解析元数据、警告 | Block 保留顺序、文本、页码、章节、表格和来源位置 |
| CanonicalDocument | `document_version_id`、规范 Block/文本、统一元数据、Schema/Canonical hash | 结构稳定可校验；不含 Chunk、Embedding 或检索分数 |
| IndexInput | 有序去重的 DocumentVersion IDs、Canonical hashes、IndexProfile 快照、输入哈希 | IndexVersion 创建后不可变 |
| ChunkDraft / IndexChunk | DocumentVersion、顺序、文本、来源位置、检索元数据、Chunk hash | Chunker 不生成向量；Enricher 不改原文 |
| ChunkSet | 可选扩展：IndexVersion、Kind、Chunker 快照/哈希、状态、数量、内容哈希 | 仅在多套切块或独立生命周期需求出现时引入；跨索引复用不在当前模型内 |
| QueryContext | 问题、历史、Workspace/User、请求 KB/Document/Tag 范围和预算 | 身份来自服务端；组件不得扩大范围 |
| ResolvedScope | 授权后的激活 Index IDs、允许 DocumentVersion IDs、过滤条件 | 由 Application/共享 ScopeResolver 解析，Retriever 不自行决定权限 |
| RetrievalPlan | 原问题、改写/子问题、路由、ResolvedScope、Top-K/候选预算 | 由 PreProcessor 生成，不含最终答案 |
| EvidenceCandidate | Chunk/Document/Index IDs、文本、Retriever、原始/归一分数、Provenance | Retriever 只返回候选，不写 Citation |
| EvidenceSet | 有序候选、融合/重排/过滤/扩展 Trace、可选估算 Token | PostProcessor 控制候选与扩展，不负责最终 Prompt 截断 |
| GenerationContext | 问题、历史、已渲染上下文、`context_evidence_ids`、Token 用量 | ContextBuilder 独占最终 Token 计量、截断与丢弃记录 |
| GenerationResult | 答案、流式标记、`used_evidence_ids`、模型用量、Trace | 实际使用证据必须是 Context/EvidenceSet 的子集 |
| Citation | 序号、Chunk/Document/Version、页码/章节、Quote、Score | 必须属于 `used_evidence_ids`；direct 路径为空 |

运行时对象默认不持久化完整重复副本；只在快照、Manifest 或 Run Trace 中保存必要子集。

## 3. 持久化业务实体

| 实体 | 责任与目标调整 |
|---|---|
| KnowledgeBase | 工作区、临时标记、`active_index_version_id`；激活指针原子切换 |
| Document | 内容哈希、当前版本、状态；只有 READY 且未删除文档可检索 |
| DocumentVersion | 原文件 `storage_key`、旧 `parsed_key/text_hash`；目标可增加 `canonical_key/hash/schema_version`、Parser/Normalizer 信息 |
| IndexVersion | 创建时保存不可变 IndexInput 和完整配置；完成后保存 Manifest |
| IndexVersionSource | 建议新表：`index_version_id + document_version_id + position + canonical_hash`，表达有序输入关系 |
| Chunk | 当前属于 DocumentVersion；目标增加可空 `index_version_id`，多套切块时再增加可空 `chunk_set_id` |
| Manifest | 输入及 Canonical hashes、Chunker/Embedding 配置、Chunk IDs/hashes、产物数量、命名空间和校验结果 |
| ConfigProfile | 不可变 Workflow/Ingestion/Index/Retrieval/Model/Prompt 配置、Schema 版本和密钥版本 |
| ChatRun | 用户范围与执行快照分离；从 `scope._config_snapshot` Backfill 到独立快照 |
| RunEvent | 只可追加，`(run_id, sequence)` 唯一，授权后游标重放 |
| IngestionJob | 用户可见录入状态和不可变解析配置快照；新流程不再以 Chunking 为必备阶段 |
| OutboxEvent / JobExecution | 消息版本、幂等键、发布/执行租约、Attempt、Heartbeat、Trace 和结构化错误 |

## 4. Chunk 所有权的三阶段模型

### Phase A：兼容共享 Chunk

```text
DocumentVersion
├── CanonicalDocument（逻辑契约，复用解析对象）
└── Legacy Chunk（index_version_id = NULL）

IndexVersion
├── frozen IndexInput（新增）
└── Manifest -> Legacy Chunk IDs
```

- 先抽取 CanonicalDocument 和 Chunker 端口，旧 Chunk ID、Citation 和向量 Point 保持。
- 此阶段**不启用同一 DocumentVersion 的多种切块配置**。
- 旧 `replace_chunks()` 只能处理尚未发布的 Legacy 中间数据。已被 IndexVersion/Manifest、向量或 Citation 引用的 Legacy Chunk 禁止原地替换；重新切块必须进入 Phase B，或按明确兼容策略创建新 DocumentVersion。

### Phase B：索引直属 Chunk（支持不同切块配置的前提）

```text
DocumentVersion -> CanonicalDocument

IndexVersion
├── IndexVersionSource[] -> DocumentVersion
├── Chunk[]（index_version_id 非空）
└── Manifest
```

- 新 Chunk 由 IndexVersion 直接拥有，建议确定性 ID 包含 IndexVersion、DocumentVersion、Chunker hash、Ordinal 和文本 hash。
- Phase B 使用 `(index_version_id, document_version_id, ordinal)` 且仅覆盖索引直属数据的 partial unique；Legacy Chunk 保留独立兼容约束。
- 查询、替换、删除、向量水化必须按 IndexVersion 过滤，不能继续读取某文档版本的全部 Chunk。
- 历史共享 Chunk 不强行归属某一个索引；需要强快照或新切块时逐个重建，不全量强制迁移。

### Phase C：按需引入 ChunkSet

仅当出现以下需求之一：

1. 一个 IndexVersion 同时包含 main、QA、parent-child 等多套 Chunk。
2. 切块集合需要独立构建、校验、清理或重试生命周期。

跨索引复用不在当前所有权模型内；未来如确有需要，必须另立内容寻址 ChunkSet 与 IndexVersion 多对多关联的 ADR。

目标关系：

```text
IndexVersion 1──N ChunkSet 1──N Chunk
```

- `(index_version_id, kind)` 唯一；一对一场景不为此单独建表。
- Phase C 使用 `(chunk_set_id, document_version_id, ordinal)` 的 `chunk_set_id IS NOT NULL` 部分唯一约束；Phase B 约束仅继续覆盖 `chunk_set_id IS NULL` 数据，因此 main/QA 可使用各自 ordinal。
- 从 Phase B 按索引分组 Backfill，保留原 Chunk ID。
- 新数据可同时进行 `index_version_id + chunk_set_id` 一致性校验，旧数据继续 fallback；跨索引共享仍不允许。

## 5. 其他关键约束

- `document_versions(document_id, version)` 唯一。
- `index_version_sources(index_version_id, document_version_id)` 唯一；保存顺序时 `(index_version_id, position)` 也唯一。
- Legacy Chunk 使用 `(document_version_id, ordinal)` 且 `index_version_id IS NULL AND chunk_set_id IS NULL` 的部分唯一索引。
- Phase B 使用 `(index_version_id, document_version_id, ordinal)` 且 `index_version_id IS NOT NULL AND chunk_set_id IS NULL` 的部分唯一索引。
- Phase C 使用 `(chunk_set_id, document_version_id, ordinal)` 且 `chunk_set_id IS NOT NULL` 的部分唯一索引；Phase B 部分唯一索引只覆盖 `chunk_set_id IS NULL`，不约束 Phase C 数据。
- 每个 KB 最多一个 ACTIVE，数据库部分唯一约束与 KB 激活指针共同保证。
- JobExecution 的 `event_id` 或稳定幂等键唯一。
- 不对 `canonical_hash/chunk_hash` 建全局唯一：相同文本出现在不同位置是合法数据。
- SQLite 与 PostgreSQL 都验证 NULL、部分唯一索引和并发行为。

## 6. 状态转换

### 知识录入

```text
uploaded -> parsing -> ready -> deleted
                |
                +-> failed -> parsing（仅未发布内容的显式重试）
```

`normalizing` 可作为内部 Trace 阶段；`chunking` 仅为旧任务兼容读取，不是新录入必备状态。已发布 READY CanonicalDocument 不得原地变为 FAILED 或被改写；修正通过新 DocumentVersion/新构建完成。Phase A 的公开 Document 状态仍按旧流程映射，不能因内部 CanonicalDocument 完成而提前 READY；切换到索引直属 Chunk 后，READY 表示 CanonicalDocument 可用，不表示已经建立索引。

### 知识索引

```text
building -> ready
building -> failed
ready -> active（首次激活）
active -> superseded（被其他版本替代）
superseded -> active（回滚）
```

READY 前必须验证输入、Canonical hashes、Chunker、Chunk IDs/hashes、向量/词法数量、Embedding 模型/维度、命名空间和 Manifest。READY 后快照与 Manifest 不可变，技术重试产生相同 Chunk ID。激活/回滚时，目标版本转为 ACTIVE、原 ACTIVE 转为 SUPERSEDED、KB 指针切换必须在同一事务完成。

### 问答与任务

```text
ChatRun: queued -> running -> succeeded / failed / cancelled
Outbox: pending -> publishing -> published / retry_scheduled / failed
JobExecution: leased -> running -> succeeded / retry_scheduled / failed / cancelled
```

终态重复投递为无操作；旧执行者提交前必须通过 fencing/版本校验。

## 7. 事务、迁移与兼容

同一 UoW 完成业务记录与 Outbox、ChatRun 与完成事件、索引激活与 KB 指针等原子操作。Reader、Parser、模型和外部存储副作用不加入 SQL 事务；使用独立命名空间、校验后激活和孤儿清理。

迁移顺序：

1. **Expand**：新增 Canonical/IndexInput/Chunk 所有权字段与索引，不删旧字段。
2. 从可信 Manifest Backfill 输入源并标记 `legacy_observed`；缺失输入的 BUILDING 索引重建，不按当前文档猜测历史快照。
3. 部署兼容读写，旧查询只处理 Legacy Chunk，旧替换仅限未发布 Legacy 中间数据；新方法只处理指定 IndexVersion。
4. 排空旧 Worker 后开启索引直属 Chunk；旧激活索引继续读取旧数据。
5. 只有 Phase C 需求成立时才增加 ChunkSet。
6. 旧字段和 fallback 在独立 Contract 版本移除。

所有迁移使用显式 Alembic 操作，不以 `create_all/drop_all` 作为生产升级或回滚方案。













