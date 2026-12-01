# 四条 RAG Pipeline 契约

## 1. 知识录入 IngestionPipeline

```text
Upload/Source
-> ObjectStore 保存原文
-> 业务事务保存 DocumentVersion + IngestionJob + Outbox
-> Reader
-> Parser
-> MetadataExtractor
-> DocumentNormalizer
-> 保存 CanonicalDocument 与元数据
-> Document READY
```

### 输入与输出

- 输入：授权后的上传/来源引用、Parser/Metadata 配置快照、任务上下文。
- 输出：CanonicalDocument、解析元数据/警告、结构化 Trace、READY 或明确失败。
- 非目标：Chunk、Embedding、Vector/Lexical 索引、答案生成。

### 验证规则

- Reader 只读取来源，Parser 只负责格式转换。
- Parser 选择及版本进入 Trace；空内容、未知格式和超时明确失败。
- Metadata 增强失败是否降级由配置决定并记录，不得静默改变结果。
- READY 只表示 CanonicalDocument 可用，不表示可以向量检索。

## 2. 知识索引 IndexingPipeline

```text
冻结 DocumentVersion IDs + IndexProfile
-> IndexVersion BUILDING + Outbox
-> 读取 CanonicalDocument
-> Chunker
-> ChunkMetadataEnricher
-> Chunk/ChunkSet
-> Embedding
-> VectorIndexWriter + LexicalIndexWriter
-> ManifestBuilder 校验
-> IndexVersion READY
-> 原子 ACTIVATE / 回滚
```

### 输入与输出

- 输入：不可变 IndexInput、Chunker/Embedding/Store 配置、任务上下文。
- 输出：隔离的索引产物、Manifest、READY/FAILED；激活是单独应用用例/原子步骤。
- 非目标：重新解析原文件、修改旧激活索引、检索或回答。

### 验证规则

- Worker 只读取创建时冻结的输入，排队后的文档变化不影响本次构建。
- Chunker 属索引策略；首期兼容共享 Chunk 且不启用多种切块配置，已发布 Legacy Chunk 禁止原地替换。支持多种配置前必须先建立 `index_version_id` 等索引所有权；ChunkSet 仅用于多套切块或独立生命周期。
- Vector/Lexical 使用 IndexVersion 独立命名空间。
- Manifest 校验文档集合、Chunk 所有权、Chunk/可选 ChunkSet、向量与词法产物数量、模型、维度和配置哈希。
- 构建失败不影响旧 ACTIVE；旧 Worker 不得覆盖更新激活版本。

## 3. 知识检索 RetrievalPipeline

```text
QueryContext
-> Workspace/User/KB/Document/Index Scope 解析
-> PreProcessors（规范化/改写/拆解/路由/过滤）
-> RetrievalPlan
-> 一个或多个 Retrievers（可并行）
-> EvidenceCandidate[]
-> fuse -> rank -> filter -> expand -> candidate_limit
-> EvidenceSet
```

### 输入与输出

- 输入：问题、历史、服务端身份、知识范围、RetrievalProfile、激活索引快照。
- 输出：授权且可追踪的 EvidenceSet；空证据是合法结果。
- 非目标：最终答案和 Citation；多轮循环由 Workflow 而非单个 Retriever 隐式决定。

### 验证规则

- Application 的 ScopeResolver 负责授权并生成 ResolvedScope；每个 Retriever 必须把 IndexFilter 应用于存储查询并标注 Provenance，不得自行决定权限或扩大范围。
- 多路候选先融合/去重再重排；上下文扩展后控制候选数量，最终 Token 计量与截断只由 Generation ContextBuilder 执行。
- LegacyHybridRetriever 已执行的融合必须显式声明，避免 PostProcessor 重复 RRF。
- 部分 Retriever 超时是否降级由 Workflow 配置决定并记录。
- PostProcessor 不得跨工作区补充上下文，不得把未检索文本伪装成证据。

## 4. 知识生成 GenerationPipeline

```text
Question + History + EvidenceSet + Prompt/Model Snapshot
-> ContextBuilder
-> PromptBuilder
-> AnswerGenerator
-> ChatModelPort（同步或流式）
-> AnswerParser
-> used_evidence_ids
-> CitationValidator
-> Answer + Citations + Usage + Trace
```

### 输入与输出

- 输入：问题、历史、EvidenceSet、不可变 Prompt/Model 配置、取消/截止信号。
- 输出：GenerationResult、合法 Citation、模型用量与 Trace。
- direct 路径 EvidenceSet 为空，Answer 可以生成，但 Citation 必须为空。

### 验证规则

- ContextBuilder 保留证据 ID 映射；截断和丢弃可追踪。
- Generator 只通过 ChatModelPort 调用模型，不读取具体客户端。
- AnswerParser 不认识或越权的 evidence ID 必须视为错误/无效引用。
- CitationValidator 不得从全部候选重新挑选无关证据。
- 模型流式中断、超时和降级产生明确事件；完成状态与完成事件原子提交。

## 5. Pipeline 组合边界

- Application 用例负责权限、事务、任务、配置快照和生命周期。
- Pipeline 负责纯数据变换及已注入端口调用，不直接创建/提交 UoW。
- Workflow 选择 Retrieval/Generation 的执行次数和顺序。
- Index 激活、ChatRun 完成和 SSE 持久化由 Application 协调，不藏在组件内部。







