# Phase 0 Research：模块化 RAG 后端重构

## 研究范围

本版规划在既有 FastAPI/DDD、可靠任务与 bella-rag 研究基础上，重点解决 RAG 内部组件边界、四条 Pipeline、数据契约和渐进迁移。Bella RAG 参考固定为提交 `da3b9145bf69a18bada43e499c87b83a8ced8777`；公开代码依赖未公开的 `ke_business`，只借鉴已核验设计，不视为完整运行基线。

## Decision 1：平台保持模块化单体，RAG 作为独立子框架

**Decision**: 保留 `backend/app/` 和 FastAPI，新建渐进演化的 `rag/` 子框架；`application` 编排业务用例，`rag` 实现文档与问答数据变换，`infrastructure` 提供适配器。

**Rationale**: 当前主要问题不是服务数量，而是 `plugins/builtin.py`、Adaptive RAG、应用服务和基础设施之间职责混合。独立 `rag/` 可建立明确依赖边界，同时避免新建仓库和分布式服务。

**Alternatives considered**:
- 全部留在 `plugins/`：插件适合扩展，不足以承载稳定 Pipeline 和核心数据契约。
- 新建独立 RAG 微服务：增加网络鉴权、事务和部署复杂度，无当前规模依据。
- 迁移 Django/LlamaIndex：破坏现有兼容且不能自动解决边界问题。

## Decision 2：按四条数据 Pipeline 划分，而不是按技术类名堆叠

**Decision**: 固定四条主流程：

```text
Ingestion:  RawDocument -> ParsedDocument -> CanonicalDocument
Indexing:   CanonicalDocument + IndexProfile -> Chunk/Index artifacts -> Manifest
Retrieval:  QueryContext -> RetrievalPlan -> EvidenceCandidate[] -> EvidenceSet
Generation: EvidenceSet + Prompt/Model config -> GenerationResult + Citations
```

**Rationale**: 每条 Pipeline 都有可独立验证的输入输出，Reader、LLM、VectorStore 等技术组件只承担其中一种职责，问题能通过数据契约定位。

**Alternatives considered**:
- 只按 reader/parser/llm/vector 建目录：会产生技术分层，但无法表达业务执行顺序。
- 所有步骤都是通用 RagStage：过于宽泛，无法阻止检索器生成答案或生成器直连向量库。

## Decision 3：CanonicalDocument 是逻辑契约，不要求新表

**Decision**: 知识录入输出统一 CanonicalDocument，包括文档版本、结构块、规范文本、元数据、Parser 信息和 Schema 版本。首期复用现有 `DocumentVersion.parsed_key`、解析对象和元数据存储。

**Rationale**: 统一表示即可解耦 Parser 与 Indexing，无需为架构命名增加数据库复杂度。

**Alternatives considered**:
- 新建 CanonicalDocument 表：当前没有额外查询需求，暂不需要。
- Parser 直接输出 Chunk：会把格式解析与索引策略耦合，拒绝。

## Decision 4：Chunker 归属 Indexing，索引所有权先行，ChunkSet 按需引入

**Decision**: 逻辑上由 Indexing Pipeline 选择 Chunker。第一期只抽取端口并复用共享 Chunk，不启用多种切块配置；需要多种配置时先增加 `chunks.index_version_id`，使查询、替换、删除和水化按索引隔离。只有多套 main/QA/parent-child Chunk 或独立生命周期需求出现时，才引入 IndexVersion 1—N ChunkSet；跨索引复用需另立内容寻址与多对多关联 ADR。

**Rationale**: 切块是索引策略，但当前 Chunk、Citation、Manifest 和向量点存在兼容关系。共享 Chunk 无法安全承载多种配置，因此索引所有权是功能前提；一对一 ChunkSet 则没有足够收益。

**Alternatives considered**:
- 首期强制 ChunkSet：数据迁移、ID 兼容和回滚成本高，且一对一套表没有收益。
- 不建立索引所有权就支持多切块：会发生串数据、误删和 Manifest 不一致，禁止。
- 永久把 Chunker 留在 Parser：无法独立演进索引策略，拒绝。

## Decision 5：组件端口按角色细分，注册表带 Kind 与版本

**Decision**: 定义 Reader、Parser、MetadataExtractor、Chunker、PreProcessor、Retriever、PostProcessor、Generator、ChatModel、Embedding、Reranker 和 Store 端口。组件描述包含 `kind + name + contract_version + config_schema`。

**Rationale**: 细粒度端口能限制副作用并支持独立 Fake；Kind 防止把 Parser 误注册为 Retriever，Schema 防止关键配置拼写错误被静默忽略。

**Alternatives considered**:
- 单一 RagStage 接口：过于宽泛，保留为工作流兼容适配而非新组件主契约。
- 全局 Service Locator 任意取组件：隐藏依赖，只有 Pipeline 构建器和 Container 可使用注册表。

## Decision 6：Retriever 只产出候选，后处理分阶段执行

**Decision**: Retriever 返回 EvidenceCandidate；PostProcessor 按 `fuse -> rank -> filter -> expand -> candidate_limit` 的受控顺序执行，输出 EvidenceSet。ContextBuilder 独占最终 Token 计量、截断与丢弃记录。独立 Retriever 可并行，多跳由 Workflow 驱动多轮 Retrieval。

**Rationale**: 融合、重排、过滤和 small-to-big 具有不同语义；受控顺序避免“未融合先重排”。候选数量控制与最终 Prompt Token 截断分开，防止重复裁剪。

**Alternatives considered**:
- 任意列表顺序：灵活但容易形成隐蔽错误，仅允许经过顺序校验的配置。
- 在 PostProcessor 和 ContextBuilder 同时做最终 Token 截断：职责重复且难以解释证据丢失，拒绝。
- Retriever 内部完成所有重排/扩展：无法复用和观测，拒绝。

## Decision 7：Generator 与 LLM 分离

**Decision**: Generator 负责上下文、Prompt、模型请求、输出解析及实际证据关系；ChatModelPort 只负责统一模型调用、流式、用量、超时和取消。CitationValidator 只从 `used_evidence_ids` 生成/验证引用。

**Rationale**: 当前 Adaptive 适配器读取具体 `.client/.model`，Tree 引用可能来自全部候选而非实际证据，必须通过数据和端口边界修复。

**Alternatives considered**:
- Generator 直接调用 OpenAI SDK：替换模型和测试困难，拒绝。
- 生成后从所有候选重新选引用：不能证明引用支持答案，拒绝。

## Decision 8：存储按职责分端口，ES 不是必需品

**Decision**: 分离 ObjectStore、DocumentStore、LexicalIndex、VectorStore 和 RunStore。当前分别使用 Local/MinIO、SQL 数据库、BM25、Qdrant/Memory 和 SQL 数据库；Elasticsearch 仅为 LexicalIndex 的可选实现。

**Rationale**: 原文件、业务元数据、词法索引、向量和运行事件具有不同一致性与查询要求，不应由巨型 Repository 或 VectorStore 一并隐藏。

**Alternatives considered**:
- 默认引入 Elasticsearch：当前没有质量和容量证据，且已有 BM25，不采用。
- 所有存储统一为一个 StoragePort：会重新形成上帝接口，拒绝。

## Decision 9：Standard/Adaptive 是编排策略，不是两套框架

**Decision**: Standard 使用顺序 Retrieval/Generation；Adaptive 增加五维分类、direct/single-hop/multi-hop 路由和多轮树检索。二者共享 PreProcessor、Retriever、PostProcessor、Generator、模型和存储端口。

**Rationale**: 保留现有算法资产，同时统一授权范围、证据水化、模型调用和引用规则。

**Alternatives considered**:
- 只保留 Adaptive：改变默认行为并扩大迁移范围。
- 引入通用 DAG/LangGraph：当前两种明确编排足够，复杂度收益不足。

## Decision 10：平台可靠性与 RAG 模块化同步推进

**Decision**: 先建立 API/SSE/权限与质量基线，并完成 UoW/可靠 Outbox 基础，再按 Ingestion、Indexing、Retrieval、Generation 垂直切片迁移。每个切片同时接入结构化 Trace、任务幂等和恢复测试。

**Rationale**: 新 Pipeline 会扩大外部副作用，如果在可靠性之前全面迁移，会放大任务丢失和半完成索引风险。

**Alternatives considered**:
- 先完成全部 RAG 移动再修复 Worker：故障窗口过长。
- 一次同时改 API、Schema 和所有 Pipeline：无法定位回归，拒绝。

## Decision 11：契约测试、组件测试与质量评测分层

**Decision**: 每种端口有通用契约套件；Parser 使用黄金文件，Retriever/PostProcessor 使用固定候选，Generator 使用 Fake LLM；真实 PostgreSQL/Qdrant/MinIO/Celery 走集成套件；检索与引用质量走独立评测。

**Rationale**: 端到端 200 不能证明 Parser 结构正确、Scope 生效或 Citation 真实，真实模型也不适合成为每次单元测试的依赖。

**Alternatives considered**:
- 只跑现有 Inline/SQLite/Memory 测试：覆盖不足。
- 所有测试调用真实模型：慢且不确定，拒绝。

## Decision 12：Bella 能力作为后续可插拔策略

**Decision**: 将 Bella 的 fast/normal/ultra/deep 理解为工作流预设，将 QA 双路召回、RRF、small-to-big 和 Plan-and-Solve 作为可选 Retriever/PostProcessor/Workflow；先完成共同契约，再按质量评测逐项引入。

**Rationale**: 这些能力能自然落在目标端口上，无需复制 Django、Kafka、ES 或进程内 Worker。

**Alternatives considered**:
- 首轮同时实现全部增强：会把架构迁移与算法变化混合，难以判断回归原因。
- 以 Bella 的 Redis 24 小时标记替代 Outbox/JobExecution：可靠性和可审计性不足。

**参考**:
- [Bella 检索策略](https://github.com/LianjiaTech/bella-rag/blob/da3b9145bf69a18bada43e499c87b83a8ced8777/app/strategy/retrieval.py)
- [Bella 文件处理](https://github.com/LianjiaTech/bella-rag/blob/da3b9145bf69a18bada43e499c87b83a8ced8777/app/services/file_service.py)
- [Bella 向量归档 ADR](https://github.com/LianjiaTech/bella-rag/blob/da3b9145bf69a18bada43e499c87b83a8ced8777/docs/adr/0002-store-vector-archives-as-s3-objects.md)

## 研究结论

技术方向无未决项：不更换 Web 框架，不默认增加服务/Broker/ES/DAG。ChunkSet 采用明确的延迟决策；性能数值通过基线测量而非预设。所有后续实现均可由契约和垂直切片验证。








