# Feature Specification: 模块化 RAG 后端渐进式重构

**Feature Branch**: `backend-refactor`（Spec Kit 规划标识；未创建 Git 分支）

**Created**: 2026-12-01

**Updated**: 2026-12-01（按四条 RAG Pipeline 重新生成）

**Status**: Draft

**Input**: User description: "按照模块化 RAG Framework 重新生成重构 specs：文件读取、解析、元数据、检索、生成、召回前后处理、LLM、Doc/ES/Vector 存储，以及知识录入、索引、检索、生成流程；参考 bella-rag。"

## User Scenarios & Testing *(mandatory)*

### User Story 1 - 独立替换 RAG 组件而不影响业务消费者 (Priority: P1)

作为后端/RAG 维护者，我希望通过稳定端口替换 Parser、Chunker、Retriever、PostProcessor、Generator、LLM 或存储实现，而不修改 FastAPI 路由、鉴权和其他 RAG 组件。

**Why this priority**: 当前解析、检索、生成和基础设施耦合，任何局部策略变化都可能扩散到整个后端。

**Independent Test**: 在同一应用用例中用测试 Fake 替换一种组件，验证其他组件、公开 API 和权限行为不变。

**Acceptance Scenarios**:

1. **Given** 一个符合 Parser 契约的新解析器，**When** 注册并配置该解析器，**Then** 知识录入用例无需修改即可产出统一 CanonicalDocument。
2. **Given** 一个符合 Retriever 契约的新检索器，**When** 加入 Retrieval Pipeline，**Then** 它输出标准 EvidenceCandidate，并由现有后处理和生成流程复用。
3. **Given** 一个符合 ChatModelPort 的新模型，**When** Generator 切换模型配置，**Then** Generator 不导入具体模型 SDK，公开回答与事件协议保持兼容。

---

### User Story 2 - 独立验证知识录入、索引、检索和生成 (Priority: P1)

作为 RAG 贡献者，我希望四条 Pipeline 能分别测试和组合，使问题可以定位到具体数据变换，而不是只能运行一次端到端问答猜测原因。

**Why this priority**: 清晰的数据契约比单纯拆分文件更能保证可维护性和可观测性。

**Independent Test**: 分别为每条 Pipeline 提供固定输入，验证输出契约、状态、Trace 和失败路径，再运行端到端组合测试。

**Acceptance Scenarios**:

1. **Given** 一个原始文件，**When** 执行知识录入，**Then** 系统保存原文件并生成带结构、来源和元数据的 CanonicalDocument，不产生或激活向量索引。
2. **Given** 一个不可变文档版本集合和索引配置，**When** 执行知识索引，**Then** 系统生成可验证的 Chunk/向量/词法索引及 Manifest，旧激活索引在构建期间不受影响。
3. **Given** 一个问题及授权范围，**When** 执行知识检索，**Then** 系统输出带来源、得分和 Provenance 的 EvidenceSet，不生成最终答案。
4. **Given** 一个 EvidenceSet，**When** 执行知识生成，**Then** 系统输出答案及实际使用证据集合，引用只能来自该集合。

---

### User Story 3 - 用相同组件运行 Standard 与 Adaptive RAG (Priority: P2)

作为算法贡献者，我希望 Standard 和 Adaptive RAG 只负责不同的编排策略，共享检索器、后处理器、生成器、模型和存储端口。

**Why this priority**: 两套重复的数据访问和证据模型会造成行为漂移，并增加修复授权、引用和性能问题的成本。

**Independent Test**: 用同一组组件 Fake 分别执行 Standard 与 Adaptive 工作流，检查共用契约、路由、证据和引用行为。

**Acceptance Scenarios**:

1. **Given** Standard 工作流，**When** 用户提问，**Then** 系统按配置执行前处理、检索、后处理和生成。
2. **Given** Adaptive 工作流，**When** 路由为 direct/single-hop/multi-hop，**Then** 分别执行无证据生成、单次检索生成或多轮检索生成，且仍使用共同组件契约。
3. **Given** Tree 多轮检索，**When** 生成答案，**Then** 最终引用能追溯到树路径实际用于生成的证据，而不是任意原始候选。

---

### User Story 4 - 可靠地执行和恢复异步任务 (Priority: P2)

作为平台运维者，我希望录入、索引和问答任务具备明确幂等、重试、恢复和可观测语义。

**Why this priority**: Pipeline 会跨数据库、对象存储、词法/向量索引和模型服务，必须能够解释并恢复部分失败。

**Independent Test**: 在任务关键副作用之间注入崩溃、重复和乱序投递，验证状态与恢复。

**Acceptance Scenarios**:

1. **Given** 同一任务重复投递，**When** Worker 执行，**Then** 不产生重复用户可见资源或覆盖更新版本。
2. **Given** 外部副作用成功但数据库状态未提交，**When** 系统恢复，**Then** 按明确策略协调、重试、补偿或标记需干预。
3. **Given** 索引构建失败，**When** 用户继续问答，**Then** 旧激活索引仍可使用，新索引不会以半成品状态参与检索。

---

### User Story 5 - 兼容地升级数据与部署 (Priority: P3)

作为发布负责人，我希望现有 API、文档、索引、配置和运行记录能分阶段迁移，并在需要时回滚或前滚修复。

**Why this priority**: 模块化目标不能以一次性重建全部数据为代价。

**Independent Test**: 使用匿名生产形态数据副本执行迁移、兼容读取、端到端验证和回滚/前滚演练。

**Acceptance Scenarios**:

1. **Given** 现有 DocumentVersion/Chunk/IndexVersion 数据，**When** 引入新 RAG 契约，**Then** 旧数据仍能完成录入、索引和问答流程。
2. **Given** 需要不同索引切块配置，**When** 启用索引直属 Chunk，**Then** 通过扩展迁移和 Backfill 隔离索引产物；只有多套切块或独立生命周期需求成立时才引入 ChunkSet。

### Edge Cases

- 未知文件类型、空解析结果、扫描 PDF、表格结构丢失、超大文件和 Parser 超时。
- MetadataExtractor 或可选 LLM 元数据增强失败，是否允许降级及其 Trace 是否明确。
- 同一 CanonicalDocument 使用不同 Chunker/Embedding 配置构建多个索引。
- 索引排队期间文档新增、删除或版本切换，已冻结构建输入不得变化。
- 多路 Retriever 返回相同 Chunk、不同分数尺度、空结果或部分超时。
- PostProcessor 顺序错误导致未融合就重排、扩展后候选过多；ContextBuilder 未正确执行最终 Token 预算。
- 跨工作区、跨知识库、已删除文档、未激活索引或跨用户 Run/SSE 的越权访问。
- 模型流式中断、答案引用不存在、证据不足和模型配置静默降级。
- Outbox/Worker 重复投递、崩溃、租约过期和外部副作用部分成功。

## Requirements *(mandatory)*

### Functional Requirements

- **FR-001**: 系统 MUST 保持 `backend/app/` 模块化单体，API 与 Worker 共享应用代码；微服务拆分不是默认目标。
- **FR-002**: 系统 MUST 建立框架无关的 `rag/` 子框架，包含 contracts、ingestion、indexing、retrieval、generation 和 workflows；不得依赖 FastAPI、ORM、Container 或具体模型 SDK。
- **FR-003**: 知识录入 MUST 分离 Reader、Parser、MetadataExtractor 和 DocumentNormalizer，并输出版本化 CanonicalDocument。
- **FR-004**: 知识索引 MUST 分离 Chunker、ChunkMetadataEnricher、Embedding、IndexWriter 和 ManifestBuilder，并冻结输入文档版本与配置。
- **FR-005**: 知识检索 MUST 分离 PreProcessor、Retriever 和 PostProcessor，输出统一 RetrievalPlan、EvidenceCandidate 和 EvidenceSet。
- **FR-006**: 知识生成 MUST 分离 ContextBuilder、PromptBuilder、AnswerGenerator、AnswerParser 和 CitationValidator；Generator 不得直接访问模型 SDK。
- **FR-007**: LLM、Embedding 和 Reranker MUST 使用独立模型端口，显式表达超时、用量、流式、取消及所需高级能力；不得读取具体模型内部 `.client`。
- **FR-008**: 存储 MUST 分离 ObjectStore、DocumentStore、LexicalIndex、VectorStore 和 RunStore 端口；BM25 为当前词法实现，Elasticsearch 仅作为可选适配器。
- **FR-009**: Pipeline 之间 MUST 使用显式、强类型、带 `schema_version` 的数据契约；持久化 JSON 在边界校验后转换为内部类型。
- **FR-010**: Standard 与 Adaptive RAG MUST 复用相同组件和证据契约，Adaptive 只增加分类、路由和多轮编排。
- **FR-011**: Chunker MUST 是独立可替换组件，逻辑上属于 Indexing Pipeline；支持不同索引切块配置前 MUST 先通过 `index_version_id` 或等价方式建立 Chunk 所有权。ChunkSet 仅在多套切块或独立生命周期需求出现时引入；跨索引复用不在当前模型内。
- **FR-012**: 生成结果 MUST 标识 `used_evidence_ids` 或等价关系，Citation 只能来自实际用于生成的证据。
- **FR-013**: 组件注册 MUST 包含 kind、name、contract_version 和配置 Schema；未知组件、版本不兼容及关键配置错误必须明确失败。
- **FR-014**: 现有 `/api/v1`、Legacy API、SSE、授权和工作区隔离 MUST 保持兼容，除非变更经过单独规格与评审。
- **FR-015**: 业务记录与 Outbox MUST 同事务提交；任务使用至少一次投递、幂等消费、租约、重试和崩溃恢复，不承诺恰好一次。
- **FR-016**: 每条 Pipeline 和每种组件端口 MUST 有独立契约测试，并覆盖相关成功、失败、授权、真实基础设施及质量回归场景。
- **FR-017**: 不得为匹配参考项目而强制迁移 Django/LlamaIndex，或默认引入 Kafka、Elasticsearch、通用 DAG/Event Sourcing；新增复杂度必须有独立 ADR 和评测依据。
- **FR-018**: 重构 MUST 提供目标目录、依赖规则、四条 Pipeline、组件/数据/模型/存储契约、迁移顺序及可执行验证指南。

### Key Entities *(include if feature involves data)*

- **RawDocument / ParsedDocument / CanonicalDocument**: 知识录入的数据转换契约；CanonicalDocument 可由现有 parsed object 与 DocumentVersion 元数据承载。
- **DocumentVersion / ChunkSet / Chunk**: 不可变文档内容与索引专属切块；ChunkSet 为可选扩展迁移。
- **IndexVersion / Manifest**: 冻结输入、模型与切块配置、索引产物和激活状态。
- **QueryContext / RetrievalPlan**: 问题、历史、授权范围、改写/拆解/路由和存储过滤计划。
- **EvidenceCandidate / EvidenceSet**: 检索候选及后处理后的标准证据集合，包含来源、得分与 Provenance。
- **GenerationResult / Citation**: 答案、实际使用证据、引用、模型用量与 Trace。
- **ChatRun / RunEvent / IngestionJob / OutboxEvent / JobExecution**: 业务运行、用户事件与可靠任务记录。
- **ConfigProfile / ComponentDescriptor**: 不可变配置及组件种类、名称、契约版本和配置 Schema。

## Success Criteria *(mandatory)*

### Measurable Outcomes

- **SC-001**: Parser、Chunker、Retriever、PostProcessor、Generator、ChatModel、Embedding、Reranker 和各类 Store 均有独立契约测试；组件替换不需要修改无关 Pipeline 或 API。
- **SC-002**: 自动依赖检查证明 `rag/` 不依赖 API、Infrastructure、Bootstrap 或具体 SDK，已知违规为零。
- **SC-003**: 四条 Pipeline 均可使用固定输入独立运行并产生符合 Schema 的输出，端到端失败能定位到具体组件和阶段。
- **SC-004**: Standard 与 Adaptive RAG 共用相同检索/生成端口；不存在 Adaptive 直接读取具体模型客户端或复制授权范围解析的路径。
- **SC-005**: 所有保留 API、SSE、Legacy 和授权契约具有自动化覆盖，未评审破坏性变化为零。
- **SC-006**: 索引输入在创建时冻结；构建失败不影响旧激活索引；启用索引直属 Chunk 后，同一 CanonicalDocument 可用不同切块配置生成互相隔离的索引产物。
- **SC-007**: 所有文档引用均属于 `used_evidence_ids`，无证据生成路径不会伪造文档引用。
- **SC-008**: 每类异步任务通过重复投递和关键崩溃点恢复测试，用户可见重复副作用为零。
- **SC-009**: 重构前后检索、引用、延迟和模型调用量有对照报告，任何退化均量化并评审。
- **SC-010**: 不引入未经 ADR 证明必要的新服务、Broker、ES、DAG 或全量数据重建节点。

## Assumptions

- 现有前端和 API 消费者继续运行，兼容优先于内部命名和目录调整。
- 保留 FastAPI、SQLAlchemy/Alembic、Celery/Redis、Qdrant/Memory、MinIO/Local 的可替换适配器策略。
- CanonicalDocument 首先是逻辑契约，可复用现有解析对象存储与 DocumentVersion，不要求新增一张表。
- 首期先抽取 Chunker 端口并保留现有共享 Chunk，此时不启用多种切块配置；需要多种配置时先建立索引直属 Chunk，ChunkSet 只用于多套切块或独立生命周期；跨索引复用需另行设计。
- Elasticsearch 是 LexicalIndexPort 的可选实现，不是目标架构的必要组件。
- 性能 SLO 通过实现前基线确定；外部模型耗时与平台自身开销分开度量。








