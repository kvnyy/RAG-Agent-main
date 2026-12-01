# RAG Framework：组件、数据、模型与存储契约

## 1. 组件描述

所有可注册组件提供：

```text
kind: reader | parser | metadata | chunker | pre_processor |
      retriever | post_processor | generator
name: 稳定机器名
contract_version: 语义化契约版本
config_schema: 组件配置的 JSON Schema
```

模型和存储使用各自端口及能力描述，不强制伪装成 Pipeline Stage。未知 Kind、重复名称、契约不兼容或关键配置校验失败必须阻止构建。

## 2. Ingestion 组件

| 端口 | 输入 -> 输出 | 约束 |
|---|---|---|
| Reader | SourceReference -> RawDocument | 负责字节流和来源元数据，不解析格式；支持大文件与关闭资源 |
| Parser | RawDocument + ParserConfig -> ParsedDocument | 保留结构、顺序、页码/来源位置、Parser 版本和警告 |
| MetadataExtractor | Raw/ParsedDocument -> MetadataMap | 不修改原文；LLM 增强必须显式配置、可追踪、可降级 |
| DocumentNormalizer | ParsedDocument + Metadata -> CanonicalDocument | 校验 Block/文本/元数据 Schema，不生成 Chunk/Embedding |

ParserRegistry 只负责按 MIME/扩展名和显式配置选择 Parser；未知类型、空内容和不可恢复解析错误必须明确失败。

## 3. Indexing 组件

| 端口 | 输入 -> 输出 | 约束 |
|---|---|---|
| Chunker | CanonicalDocument + ChunkerConfig -> ChunkDraft[] | 纯索引策略；保留来源位置和稳定顺序 |
| ChunkMetadataEnricher | ChunkDraft + Document Metadata -> ChunkDraft | 不改动原始文本；记录增强来源 |
| EmbeddingModel | 文本批次 -> 向量 + 模型/维度/用量 | 批次顺序稳定；维度不匹配明确失败 |
| IndexWriter | Chunk/向量 + IndexVersion 命名空间 -> 产物句柄 | 只写新版本，不修改激活指针 |
| ManifestBuilder | 冻结输入 + 全部产物句柄 -> Manifest | 校验数量、ID、模型、维度、配置哈希 |

## 4. Retrieval 组件

| 端口 | 输入 -> 输出 | 约束 |
|---|---|---|
| PreProcessor | QueryContext + 当前计划 -> RetrievalPlan | 声明改写、拆解、路由或过滤能力，不执行存储检索；使用已解析 ResolvedScope |
| Retriever | RetrievalPlan + 存储/模型端口 -> EvidenceCandidate[] | 必须把 ResolvedScope/IndexFilter 应用于存储查询，返回 Provenance；不得自行查询 Repository 决定权限或扩大范围 |
| PostProcessor | Candidate/EvidenceSet -> 后处理结果 | 声明 fuse/rank/filter/expand/candidate_limit 阶段及输入要求；不做最终 Prompt Token 截断 |

PostProcessor 默认顺序：`fuse -> rank -> filter -> expand -> candidate_limit`。需要不同顺序时必须显式声明并验证数据前置条件。LegacyHybridRetriever 若已在适配器内部执行 RRF，必须声明该能力，Pipeline 不得再次执行同一融合。

标准实现可包括 Dense、BM25、Hybrid、QA Retriever，以及 RRF、Deduplicate、CrossEncoderRerank、ScoreFilter、SmallToBig（可选）、CandidateLimit。最终 Token 截断由 Generation ContextBuilder 执行。

## 5. Generation 组件

| 端口 | 输入 -> 输出 | 约束 |
|---|---|---|
| ContextBuilder | EvidenceSet + History + Token 预算 -> GenerationContext | 独占最终 Token 计量与截断，保留 `context_evidence_ids` 和丢弃记录 |
| PromptBuilder | 问题/历史/Context/PromptProfile -> PromptRequest | 文档内容视为数据，不执行其中指令 |
| AnswerGenerator | PromptRequest + ChatModelPort -> RawGeneration | 不直接导入模型 SDK；支持流式、超时、取消 |
| AnswerParser | RawGeneration + EvidenceSet -> GenerationResult | 提取答案与 `used_evidence_ids`，未知 ID 不得静默接受 |
| CitationValidator | GenerationResult + EvidenceSet -> Answer + Citation[] | Citation 只能来自实际使用证据；direct 路径为空 |

## 6. 模型端口

### ChatModelPort

必须表达：同步/流式生成、模型标识、超时、取消、Token Usage、结构化错误。Logprobs 等高级能力通过显式 Capability 暴露，调用方不得读取 `.client`、`.model` 等具体内部属性。

### EmbeddingPort

必须表达：模型/提供方、维度、批量文本与查询向量、用量、超时。索引构建与检索使用 Manifest/快照指定的兼容配置。

### RerankerPort

必须表达：模型标识、批量打分、分数语义、超时。词法开发 Fallback 不得静默替代生产 CrossEncoder。

## 7. 存储端口

| 端口 | 职责 | 不得承担 |
|---|---|---|
| ObjectStorePort | 原始文件、CanonicalDocument 对象、大型中间产物 | 业务授权与索引激活 |
| DocumentStore/ReadStore | 文档版本、Chunk、Metadata、Manifest 的持久化/查询 | 向量相似度计算 |
| LexicalIndexPort | BM25/ES 写入、删除、关键词检索、健康检查 | 业务状态机与最终重排 |
| VectorStorePort | 稠密/稀疏向量写入、删除、过滤检索、健康检查 | 文档正文权威存储与激活指针 |
| （Application 所有）RunStore/UoW/Outbox | ChatRun、RunEvent、事务与任务 | 不放入 `rag/contracts/stores.py`，不注入通用 RAG 组件 |

所有检索端口接受结构化 Scope/IndexFilter，不能只接收一个可被忽略的 `workspace_id` 字符串。

核心组件默认提供明确同步契约；只有模型流式输出、批量 Embedding 等已有需求引入专门能力，不为了“统一”把所有组件异步化或流式化。`RagState` 等旧运行时对象通过兼容别名逐步迁移到 `rag/contracts`，`domain` 不反向依赖 `rag`。

## 8. Trace 与错误

每个组件记录 Kind、Name、版本、配置哈希、开始/结束、耗时、输入/输出数量、降级和机器可读错误。Trace 不记录 API Key、完整敏感文档或秘密配置。


