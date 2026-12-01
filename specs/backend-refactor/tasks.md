---
description: "Tasks for 模块化 RAG 后端渐进式重构"
---

# Tasks: 模块化 RAG 后端渐进式重构

**Input**: Design documents from `/specs/backend-refactor/`

**Prerequisites**: plan.md、spec.md、research.md、data-model.md、contracts/、quickstart.md

**Tests**: 本规格 FR-016 与 Constitution III 明确要求组件、Pipeline、成功/失败/授权、真实基础设施和故障恢复测试，因此各故事均包含先失败测试任务。

**Organization**: 按 spec.md 的 US1–US5 和优先级组织；US2 内部依次交付四条 Pipeline，但保持同一故事的可独立验收边界。

## Format: `[ID] [P?] [Story?] Description with file path`

- **[P]**: 前置依赖完成后可与相邻任务并行，且写集不重叠。
- **[Story]**: `[US1]`–`[US5]` 对应 spec.md；Setup、Foundational、Polish 不使用故事标签。
- 每个任务均给出精确文件路径；测试任务必须先于对应实现执行并确认失败。

## Phase 1: Setup（兼容与质量基线）

**Purpose**: 冻结当前公开行为、建立可比较的基线，并创建最小 RAG 包结构；不得在此阶段改变业务行为。

- [ ] T001 [P] 从当前 FastAPI 路由和 Pydantic Schema 生成机器可读 OpenAPI 基线，覆盖所有 `/api/v1` 路由并保存到 `tests/platform/contract/fixtures/openapi_v1.json`
- [ ] T002 [P] 录制 SSE 与 Legacy 响应基线到 `tests/platform/contract/fixtures/sse_legacy.json`，明确事件 ID、类型、顺序、`Last-Event-ID` 以及 `/ask/stream` 当前完整答案 `PlainTextResponse` 行为
- [ ] T003 [P] 为现有 HTTP 成功、校验失败、未认证、角色不足、跨工作区和同工作区跨用户 Run/SSE 行为添加基线测试到 `tests/platform/contract/test_api_baseline.py`
- [ ] T004 [P] 实现固定数据与模型配置的解析、检索、引用、延迟和模型调用量基线采集脚本 `scripts/capture_rag_baseline.py`，外部模型必须可替换为 Fake
- [ ] T005 运行基线采集并将数据版本、配置哈希、指标和未测量项记录到 `reports/backend_refactor/baseline.json`，不得虚构性能 SLO
- [ ] T006 [P] 建立迁移期依赖例外登记表 `docs/architecture/refactor-exceptions.md`，逐项记录文件、所有者、建立原因和移除切片
- [ ] T007 按实施计划创建 `backend/app/rag/` 及 contracts、ingestion、indexing、retrieval、generation、workflows 最小包结构，只添加包初始化文件，不一次性移动现有模块

---

## Phase 2: Foundational（共享契约与安全底座）

**Purpose**: 建立所有故事共享的版本化 DTO、依赖门禁、事务端口、配置快照和可观测性。

**⚠️ CRITICAL**: 本阶段完成前不得开始用户故事实现。

- [ ] T008 [P] 先添加跨组件 `schema_version`、不可变快照、未知 evidence ID 和 Trace 脱敏失败测试到 `tests/platform/components/test_contract_schemas.py`
- [ ] T009 [P] 先添加 RAG、domain、application、adaptive_rag、plugins 的禁止依赖及模型内部属性访问检查到 `tests/platform/test_domain_and_architecture.py`
- [ ] T010 实现带 `schema_version`、配置哈希、结构化错误和组件 Trace 基类的 `backend/app/rag/contracts/base.py`，Trace 不得包含 API Key、完整敏感文档或秘密配置
- [ ] T011 [P] 在 `backend/app/rag/contracts/documents.py` 定义 SourceReference、RawDocument、ParsedDocument、DocumentBlock、CanonicalDocument；CanonicalDocument 必须包含 `document_version_id`、规范 Block/文本、统一元数据、Schema/Canonical hash，且不含 Chunk、Embedding 或检索分数
- [ ] T012 [P] 在 `backend/app/rag/contracts/indexing.py` 定义 IndexInput、ChunkDraft、IndexChunk、Manifest；IndexInput 必须包含有序去重的 DocumentVersion IDs、Canonical hashes、IndexProfile 快照和输入哈希，IndexVersion 创建后不可变
- [ ] T013 [P] 在 `backend/app/rag/contracts/retrieval.py` 定义 QueryContext、ResolvedScope、RetrievalPlan、EvidenceCandidate、EvidenceSet；ResolvedScope 必须包含授权后的激活 Index IDs、允许 DocumentVersion IDs 和过滤条件，身份只能来自服务端
- [ ] T014 [P] 在 `backend/app/rag/contracts/generation.py` 定义 GenerationContext、GenerationResult、Citation；`used_evidence_ids` 必须是 Context/EvidenceSet 子集，Citation 必须属于 `used_evidence_ids` 且 direct 路径为空
- [ ] T015 在 `backend/pyproject.toml` 增加 Import Linter 门禁，禁止 `rag` 导入 api、application、infrastructure、bootstrap、adaptive_rag、plugins 或具体 SDK，并保持 domain/application 现有约束
- [ ] T016 在 `backend/app/application/ports/runtime.py` 定义 UnitOfWork、Outbox、JobDispatcher、Authorization 和 Clock 端口，保持业务 Repository 与通用 RAG Store 分离
- [ ] T017 在 `backend/app/infrastructure/database.py` 实现 UnitOfWork 事务边界，使业务记录与 Outbox、ChatRun 与完成事件、索引激活与 KB 指针可在同一事务提交
- [ ] T018 [P] 在 `backend/app/application/configuration.py` 实现默认值解析后的不可变 Workflow/Ingestion/Index/Retrieval/Model/Prompt 快照及 Schema 校验，未知关键字段和契约不兼容必须 fail-fast
- [ ] T019 [P] 在 `backend/app/infrastructure/observability.py` 实现组件 Kind、Name、版本、配置哈希、耗时、输入/输出数量、降级和机器可读错误的结构化 Trace 适配器

**Checkpoint**: 共享契约、依赖门禁、事务与配置底座就绪。

---

## Phase 3: User Story 1 - 独立替换 RAG 组件而不影响业务消费者 (Priority: P1) 🎯 MVP

**Goal**: 通过稳定端口和注册表替换任一 RAG 组件，而不修改 FastAPI 路由、鉴权或无关组件。

**Independent Test**: 在同一应用用例中分别以 Fake 替换 Parser、Retriever 和 ChatModel，验证统一输出、公开 API 快照和权限测试均不变化。

### Tests for User Story 1（先编写并确认因缺少实现而失败）

- [ ] T020 [P] [US1] 在 `tests/platform/components/test_ingestion_components.py` 编写 Reader、Parser、MetadataExtractor、DocumentNormalizer 通用契约与 Fake 替换测试，覆盖未知类型、空内容、Parser 超时和显式 Metadata 降级
- [ ] T021 [P] [US1] 在 `tests/platform/components/test_indexing_components.py` 编写 Chunker、ChunkMetadataEnricher、EmbeddingModel、IndexWriter、ManifestBuilder 契约测试，固定顺序并覆盖维度不匹配和产物数量错误
- [ ] T022 [P] [US1] 在 `tests/platform/components/test_retrieval_components.py` 编写 PreProcessor、Retriever、PostProcessor 契约测试，证明 Retriever 应用 ResolvedScope/IndexFilter 且不自行查询 Repository 决定权限
- [ ] T023 [P] [US1] 在 `tests/platform/components/test_generation_components.py` 编写 Generator 与 ChatModel Fake 替换测试，覆盖同步、流式、Usage、超时、取消、未知证据 ID 和 direct 零引用
- [ ] T024 [P] [US1] 在 `tests/platform/components/test_model_store_components.py` 编写 Embedding、Reranker、ObjectStore、DocumentReadStore、LexicalIndex、VectorStore 独立端口测试及结构化 Scope 过滤测试
- [ ] T025 [P] [US1] 在 `tests/platform/components/test_component_registry.py` 编写注册表测试，要求 `kind + name` 唯一键、`contract_version` 和 `config_schema`，未知组件、版本不兼容及关键配置错误必须明确失败

### Implementation for User Story 1

- [ ] T026 [US1] 在 `backend/app/rag/contracts/components.py` 定义 ComponentDescriptor 及 Reader、Parser、MetadataExtractor、DocumentNormalizer、Chunker、ChunkMetadataEnricher、PreProcessor、Retriever、PostProcessor、Generator 细粒度端口
- [ ] T027 [P] [US1] 在 `backend/app/rag/contracts/models.py` 定义 ChatModelPort、EmbeddingPort、RerankerPort，表达模型标识、维度、批量顺序、Usage、超时、取消和 Capability，禁止调用方读取 `.client`、`.model`
- [ ] T028 [P] [US1] 在 `backend/app/rag/contracts/stores.py` 定义 DocumentReadStore、LexicalIndexPort、VectorStorePort 和健康检查，所有检索端口接受结构化 Scope/IndexFilter，RunStore/UoW/Outbox 不得放入该文件
- [ ] T029 [US1] 在 `backend/app/bootstrap/component_registry.py` 实现按 `kind + name` 注册和解析的 ComponentRegistry，保存 `contract_version` 与 `config_schema`，只允许 Container/PipelineBuilder 查询
- [ ] T030 [P] [US1] 在 `backend/app/infrastructure/parsing.py` 将现有文件读取、PDF/DOCX/MD/HTML/CSV/XLSX 解析和元数据逻辑适配到细粒度端口，Reader 不解析格式且 Parser 不生成 Chunk
- [ ] T031 [P] [US1] 在 `backend/app/infrastructure/models.py` 将现有聊天模型适配到 ChatModelPort，封装同步/流式、Usage、Logprobs Capability、超时、取消及结构化错误，生产降级必须显式可观测
- [ ] T032 [P] [US1] 在 `backend/app/infrastructure/embeddings.py` 将现有嵌入与重排实现适配到 EmbeddingPort/RerankerPort，保持批次顺序、模型/维度快照和分数语义，禁止静默用开发 Fallback 替代生产 CrossEncoder
- [ ] T033 [P] [US1] 在 `backend/app/infrastructure/vector.py` 将 Memory/Qdrant 适配到 VectorStorePort，支持版本命名空间、结构化过滤、删除和健康检查，不承担正文权威存储或激活指针
- [ ] T034 [P] [US1] 在 `backend/app/infrastructure/bm25.py` 将 BM25 适配到 LexicalIndexPort，支持写入、删除、过滤检索和健康检查，不在本任务引入 Elasticsearch
- [ ] T035 [P] [US1] 在 `backend/app/infrastructure/storage.py` 将 Local/MinIO 适配到 ObjectStorePort，支持原文、CanonicalDocument 和大型中间产物，保持业务授权与索引激活在 Application
- [ ] T036 [P] [US1] 在 `backend/app/infrastructure/repositories.py` 提供 DocumentReadStore 适配，隔离文档版本、Chunk、Metadata、Manifest 查询，不把向量相似度计算加入该端口
- [ ] T037 [P] [US1] 在 `backend/app/plugins/registry.py` 增加旧 PluginRegistry/RagStage 兼容适配器，使旧组件可注册但新细粒度组件不被迫实现通用 RagStage
- [ ] T038 [US1] 在 `backend/app/infrastructure/container.py` 通过 ComponentRegistry 和显式依赖装配全部适配器，运行期组件不得读取环境变量或从全局注册表自行获取依赖
- [ ] T039 [US1] 在 `tests/platform/components/test_component_substitution.py` 用同一应用用例完成 Parser、Retriever、ChatModel 的端到端 Fake 替换，并复跑 `tests/platform/contract/test_api_baseline.py` 证明公开行为与权限不变

**Checkpoint**: User Story 1 可按上述 Independent Test 单独验收，并必须通过既有公开契约回归。

---

## Phase 4: User Story 2 - 独立验证知识录入、索引、检索和生成 (Priority: P1)

**Goal**: 交付四条可分别测试、可组合且具有明确输入输出与失败边界的 Pipeline。

**Independent Test**: 分别用固定输入运行四条 Pipeline，验证 CanonicalDocument、Manifest、EvidenceSet、GenerationResult/Citation 及 Trace，再执行上传到问答的组合测试。

### Tests for User Story 2（先编写并确认因缺少实现而失败）

- [ ] T040 [P] [US2] 在 `tests/platform/pipelines/test_ingestion_pipeline.py` 添加 Raw→Parsed→Canonical 黄金文件与失败测试，覆盖 PDF/DOCX/MD/HTML/CSV/XLSX、空解析、未知格式、超时、Metadata 降级及录入不产生索引副作用
- [ ] T041 [P] [US2] 在 `tests/platform/pipelines/test_indexing_pipeline.py` 添加冻结输入、Chunk 所有权、维度/数量 Manifest 校验、A/B 激活与 `superseded → active` 回滚测试，构建失败不得影响旧 ACTIVE
- [ ] T042 [P] [US2] 在 `tests/platform/pipelines/test_retrieval_pipeline.py` 添加固定候选测试，验证 `fuse -> rank -> filter -> expand -> candidate_limit`、空证据、部分超时、显式降级、Provenance 和 LegacyHybrid 不重复 RRF
- [ ] T043 [P] [US2] 在 `tests/platform/pipelines/test_generation_pipeline.py` 添加 ContextBuilder 最终 Token 截断、流式中断、Usage、取消、未知 evidence ID、`used_evidence_ids` 子集及 Citation 合法性测试
- [ ] T044 [P] [US2] 在 `tests/platform/pipelines/test_pipeline_composition.py` 添加上传→Canonical READY→独立索引构建/激活→EvidenceSet→GenerationResult 的端到端 Fake 测试和跨工作区拒绝测试

### IngestionPipeline implementation

- [ ] T045 [US2] 在 `backend/app/rag/ingestion/readers/object_store.py` 实现授权后 SourceReference 的流式 Reader，确保大文件句柄释放且 Reader 不解析格式
- [ ] T046 [US2] 在 `backend/app/rag/ingestion/parsers/registry.py` 实现按 MIME/扩展名和显式配置选择 Parser 的注册表，记录 Parser 名称/版本，未知类型、空内容和不可恢复错误明确失败
- [ ] T047 [P] [US2] 在 `backend/app/rag/ingestion/metadata/default.py` 实现 MetadataExtractor，保持原文不变；LLM 增强必须显式配置、可追踪并按配置降级
- [ ] T048 [P] [US2] 在 `backend/app/rag/ingestion/normalizers/default.py` 实现 DocumentNormalizer，校验 Block 顺序、文本、页码/章节/表格、来源位置、Metadata Schema 和 Canonical hash
- [ ] T049 [US2] 在 `backend/app/rag/ingestion/pipeline.py` 组合 Reader→Parser→MetadataExtractor→DocumentNormalizer，只输出 CanonicalDocument、警告和 Trace，不创建 Chunk/Embedding/索引
- [ ] T050 [US2] 在 `backend/app/application/knowledge.py` 用 UnitOfWork 保存原文、DocumentVersion、不可变解析配置快照、IngestionJob 与 Outbox，并接入 IngestionPipeline；`document_versions(document_id, version)` 必须唯一，Phase A 公开状态保持旧映射且不得提前 READY

### IndexingPipeline implementation

- [ ] T051 [US2] 在 `backend/app/migrations/versions/20261201_0002_freeze_index_inputs.py` 新增 IndexVersionSource 与冻结输入字段，约束 `(index_version_id, document_version_id)` 和 `(index_version_id, position)` 均唯一，不删除旧字段且不使用 `create_all/drop_all`
- [ ] T052 [US2] 在 `backend/app/domain/models.py` 增加 IndexVersionSource、不可变 IndexInput/Manifest 和 `document_version_id + version` 等校验，READY 后快照与 Manifest 不可变且技术重试产生相同 Chunk ID
- [ ] T053 [US2] 在 `backend/app/infrastructure/database.py` 增加 IndexVersionSource ORM、Canonical/IndexInput 字段和索引，保留 Legacy Chunk、Citation 与 Vector Point 兼容读取
- [ ] T054 [US2] 在 `backend/app/infrastructure/repositories.py` 实现有序冻结源读取和 Legacy Chunk 发布保护：`replace_chunks()` 只能处理尚未发布的 Legacy 中间数据，已被 IndexVersion/Manifest、向量或 Citation 引用的 Legacy Chunk 禁止原地替换
- [ ] T055 [P] [US2] 在 `backend/app/rag/indexing/chunkers/legacy.py` 抽取保留稳定顺序、来源位置和旧 ID 的 Chunker；Phase A 不启用同一 DocumentVersion 的多种切块配置，Chunker 不生成向量
- [ ] T056 [P] [US2] 在 `backend/app/rag/indexing/enrichers/default.py` 实现 ChunkMetadataEnricher，只增加检索元数据和增强来源，不改动原始文本或 Chunk hash 语义
- [ ] T057 [P] [US2] 在 `backend/app/rag/indexing/writers/composite.py` 实现只写新 IndexVersion 命名空间的 Vector/Lexical 组合 Writer，不修改激活指针或旧索引
- [ ] T058 [P] [US2] 在 `backend/app/rag/indexing/manifests/builder.py` 实现 ManifestBuilder，READY 前校验输入、Canonical hashes、Chunker、Chunk IDs/hashes、向量/词法数量、Embedding 模型/维度、命名空间和配置哈希
- [ ] T059 [US2] 在 `backend/app/rag/indexing/pipeline.py` 组合冻结输入读取→Chunker→Enricher→Embedding→Writers→ManifestBuilder，失败只产生 FAILED，不激活半成品且不重新解析原文件
- [ ] T060 [US2] 在 `backend/app/application/indexing.py` 实现创建时冻结、独立激活与回滚；目标版本转 ACTIVE、原 ACTIVE 转 SUPERSEDED、KB 指针切换必须同一事务，支持 `superseded → active` 并阻止旧 Worker 覆盖更新版本

### RetrievalPipeline implementation

- [ ] T061 [US2] 在 `backend/app/application/scope.py` 实现共享 ScopeResolver，依据服务端 Workspace/User/KB/Document/Tag 和激活索引快照生成 ResolvedScope，排除已删除文档和未激活索引
- [ ] T062 [P] [US2] 在 `backend/app/rag/retrieval/preprocessors/default.py` 实现规范化、改写、拆解、路由和过滤 PreProcessor，只生成 RetrievalPlan 并使用已解析 ResolvedScope，不执行存储检索
- [ ] T063 [P] [US2] 在 `backend/app/rag/retrieval/retrievers/dense.py` 实现 Dense Retriever，将 IndexFilter 传给 VectorStore 并输出带 Chunk/Document/Index IDs、原始/归一分数和 Provenance 的 EvidenceCandidate
- [ ] T064 [P] [US2] 在 `backend/app/rag/retrieval/retrievers/lexical.py` 实现 BM25 Retriever，应用相同 ResolvedScope/IndexFilter 并输出标准 EvidenceCandidate，不生成答案或 Citation
- [ ] T065 [P] [US2] 在 `backend/app/rag/retrieval/retrievers/hybrid.py` 实现可并行多路 Hybrid Retriever并声明内部融合能力，部分超时是否降级由配置决定且必须记录 Trace
- [ ] T066 [P] [US2] 在 `backend/app/rag/retrieval/postprocessors/pipeline.py` 实现受控 `fuse -> rank -> filter -> expand -> candidate_limit`，校验自定义顺序前置条件、避免重复 RRF、禁止跨工作区扩展且不执行最终 Prompt Token 截断
- [ ] T067 [US2] 在 `backend/app/rag/retrieval/pipeline.py` 组合 PreProcessors→Retrievers→PostProcessors，输出授权 EvidenceSet；多轮循环留给 Workflow，空证据作为合法结果返回

### GenerationPipeline implementation

- [ ] T068 [P] [US2] 在 `backend/app/rag/generation/context/default.py` 实现 ContextBuilder，独占最终 Token 计量、截断与丢弃记录，并保存渲染上下文、`context_evidence_ids` 和 Token 用量
- [ ] T069 [P] [US2] 在 `backend/app/rag/generation/prompts/default.py` 实现 PromptBuilder，将问题、历史、Context 和不可变 PromptProfile 转为 PromptRequest，文档内容只作为数据且不执行其中指令
- [ ] T070 [P] [US2] 在 `backend/app/rag/generation/generators/default.py` 实现 AnswerGenerator 与 AnswerParser，只通过 ChatModelPort 调用同步/流式模型并提取 `used_evidence_ids`，未知或越权 ID 必须报错
- [ ] T071 [P] [US2] 在 `backend/app/rag/generation/citations/validator.py` 实现 CitationValidator，只从实际 `used_evidence_ids` 生成序号、Chunk/Document/Version、页码/章节、Quote、Score，direct 路径 Citation 为空
- [ ] T072 [US2] 在 `backend/app/rag/generation/pipeline.py` 组合 ContextBuilder→PromptBuilder→AnswerGenerator→AnswerParser→CitationValidator，输出 GenerationResult、Usage 和 Trace，不查询检索存储

### Application integration and story verification

- [ ] T073 [US2] 在 `backend/app/infrastructure/vector.py` 落实 IndexVersion 独立命名空间、ResolvedScope/IndexFilter 和按当前 IndexVersion 水化，维度不兼容必须明确失败
- [ ] T074 [US2] 在 `backend/app/infrastructure/bm25.py` 落实版本化词法写入、相同结构化过滤和产物计数，保证 BM25 与向量 Manifest 可一致性校验
- [ ] T075 [US2] 在 `backend/app/infrastructure/repositories.py` 实现 CanonicalDocument/Manifest 持久化与按所有权水化，旧查询只处理 Legacy Chunk，新查询不得读取某 DocumentVersion 的全部 Chunk
- [ ] T076 [US2] 在 `backend/app/application/chat.py` 接入 RetrievalPipeline 与 GenerationPipeline，保持现有 RagState/API/SSE 兼容别名，不让 Pipeline 直接创建或提交 UnitOfWork
- [ ] T077 [US2] 在 `backend/app/infrastructure/container.py` 装配四条 Pipeline 及配置快照，保持 API/Worker/ legacy 只调用 Application 用例
- [ ] T078 [US2] 执行四条 Pipeline 独立与组合验证，将实际命令、固定输入、输出 Schema、失败/授权结果和未运行项记录到 `reports/backend_refactor/pipeline-validation.md`
- [ ] T079 [US2] 在 `tests/platform/contract/test_api_baseline.py` 比较切换前后 OpenAPI、SSE、Legacy 和授权快照，禁止通过修改预期响应隐藏回归

**Checkpoint**: User Story 2 可按上述 Independent Test 单独验收，并必须通过既有公开契约回归。

---

## Phase 5: User Story 3 - 用相同组件运行 Standard 与 Adaptive RAG (Priority: P2)

**Goal**: 将 Standard 和 Adaptive 收敛为共同 Pipeline 上的不同编排，而不是两套数据访问和证据框架。

**Independent Test**: 用同一组组件 Fake 分别运行 Standard 与 Adaptive，覆盖 direct/single-hop/multi-hop、预算终止、Tree 路径证据和相同 Scope/Citation 契约。

### Tests for User Story 3（先编写并确认失败）

- [ ] T080 [P] [US3] 在 `tests/platform/pipelines/test_standard_workflow.py` 验证 Standard 只组合一次 RetrievalPipeline 与 GenerationPipeline，不重复 Pre/Post/Citation，且 `standard_v1` 公开行为无回归
- [ ] T081 [P] [US3] 在 `tests/platform/test_adaptive_rag_domain.py` 扩展全部分类/路由组合、direct 零检索零引用、单跳、多跳和预算终止测试，断言 Adaptive 不直接访问具体模型客户端或复制 Scope 解析
- [ ] T082 [P] [US3] 在 `tests/platform/pipelines/test_adaptive_tree_evidence.py` 验证 Tree 的 `used_evidence_ids` 仅来自树路径实际用于生成的证据，Citation 不得从全部候选补选

### Implementation for User Story 3

- [ ] T083 [US3] 在 `backend/app/rag/workflows/runtime.py` 定义 WorkflowRuntime、WorkflowCatalog 和 PipelineBuilder，统一共同输入、ResolvedScope、配置快照、执行结果与组件能力校验
- [ ] T084 [US3] 在 `backend/app/rag/workflows/standard.py` 用共同 PipelineBuilder 实现 Standard 的 RetrievalPipeline→GenerationPipeline 编排，所有阶段仅在所属 Pipeline 内执行一次
- [ ] T085 [US3] 在 `backend/app/adaptive_rag/executor.py` 将 AdaptiveRagExecutor 改为 WorkflowRuntime 适配器，仅负责分类、路由和执行次数，复用 Retrieval/Generation Pipeline
- [ ] T086 [P] [US3] 在 `backend/app/adaptive_rag/retrieval.py` 移除独立授权范围解析和具体存储访问，所有单跳/多跳检索使用共同 ResolvedScope、Retriever 与 PostProcessor
- [ ] T087 [P] [US3] 在 `backend/app/adaptive_rag/tree.py` 传播树路径实际 `context_evidence_ids` 与 `used_evidence_ids`，将预算终止和 Trace 接入共同 GenerationResult
- [ ] T088 [P] [US3] 在 `backend/app/adaptive_rag/api_language_model.py` 移除 `.client`、`.model` 等内部属性穿透，模型流式、Usage、超时、取消和 Capability 全部通过 ChatModelPort
- [ ] T089 [US3] 在 `backend/app/plugins/registry.py` 将旧 RagStage 和 `standard_v1` 快照接入 WorkflowRuntime 兼容适配器，登记保留例外及移除窗口
- [ ] T090 [US3] 在 `backend/app/application/configuration.py` 将 fast/normal/ultra/deep 映射为不可变配置预设并保存默认值解析后的快照，不同时实施 QA 双路、small-to-big、ES 或 Plan-and-Solve
- [ ] T091 [US3] 在 `backend/app/application/chat.py` 只依赖 WorkflowRuntime/Catalog 选择 Standard 或 Adaptive，不直接实例化 AdaptiveRagExecutor 或具体 PluginRegistry
- [ ] T092 [US3] 在 `backend/app/infrastructure/container.py` 注册 Standard/Adaptive Workflow 及兼容适配器，保持基础设施装配不进入 `rag/workflows`

**Checkpoint**: User Story 3 可按上述 Independent Test 单独验收，并必须通过既有公开契约回归。

---

## Phase 6: User Story 4 - 可靠地执行和恢复异步任务 (Priority: P2)

**Goal**: 为录入、索引和问答任务提供至少一次投递、幂等消费、租约、fencing、重试和可观测恢复语义。

**Independent Test**: 在 Chunk、向量、词法、Manifest、模型调用和数据库提交之间注入崩溃、重复、乱序与租约过期，验证无重复用户可见副作用且旧 ACTIVE 可用。

### Tests for User Story 4（先编写并确认失败）

- [ ] T093 [P] [US4] 在 `tests/platform/fault_injection/test_outbox_relay.py` 覆盖业务记录与 Outbox 原子性、至少一次投递、dispatcher 接受后发布、退避、最大尝试、永久错误和过期租约恢复
- [ ] T094 [P] [US4] 在 `tests/platform/fault_injection/test_ingestion_recovery.py` 覆盖重复 `ingest_document`、版本化中间键、外部写入后崩溃和 READY 前当前版本校验，已完成任务必须退出
- [ ] T095 [P] [US4] 在 `tests/platform/fault_injection/test_index_recovery.py` 在 Chunk、向量、词法和 Manifest 提交后分别崩溃，验证独立命名空间、条件激活、fencing 和旧 ACTIVE 持续可检索
- [ ] T096 [P] [US4] 在 `tests/platform/fault_injection/test_chat_recovery.py` 覆盖终态重复投递无操作、租约过期旧 Worker 拒绝提交、模型中断及 ChatRun 答案/完成状态/完成事件原子性，禁止交错 SSE

### Implementation for User Story 4

- [ ] T097 [US4] 在 `backend/app/migrations/versions/20261201_0003_reliable_job_execution.py` 增加版本化 Outbox 与 JobExecution 字段/索引，JobExecution 的 `event_id` 或稳定幂等键唯一，保留旧任务兼容数据
- [ ] T098 [US4] 在 `backend/app/domain/models.py` 实现 Outbox `pending -> publishing -> published / retry_scheduled / failed`、JobExecution `leased -> running -> succeeded / retry_scheduled / failed / cancelled` 和 ChatRun 终态不变量
- [ ] T099 [US4] 在 `backend/app/infrastructure/database.py` 增加消息版本、幂等键、发布/执行租约、Attempt、Heartbeat、fencing token、Trace 和结构化错误 ORM 字段
- [ ] T100 [US4] 在 `backend/app/application/ports/runtime.py` 扩展 Outbox/Jobs 端口以支持租约、心跳、fencing、可重试/永久错误和幂等执行，不承诺恰好一次
- [ ] T101 [US4] 在 `backend/app/infrastructure/repositories.py` 实现原子租约获取、心跳、条件完成、RunEvent `(run_id, sequence)` 唯一及终态重复无操作
- [ ] T102 [US4] 在 `backend/app/infrastructure/jobs.py` 重写 OutboxRelay 与 Immediate/Thread/Celery 分发语义，消息被 dispatcher 接受后才标记 published，并实现退避、最大尝试和崩溃恢复
- [ ] T103 [US4] 在 `backend/app/infrastructure/celery_tasks.py` 实现版本化信封校验、唯一 JobExecution、心跳和 fencing 消费，`workspace_id` 只用于关联且 Worker 重新校验聚合及当前状态
- [ ] T104 [US4] 在 `backend/app/application/operations.py` 将任务分发到显式处理器，信封包含 `schema_version`、event_id、event_type、idempotency_key、aggregate、trace_id、occurred_at 和独立 payload，未知类型明确失败
- [ ] T105 [US4] 在 `backend/app/application/knowledge.py` 实现 `文档版本 + 解析配置哈希` 幂等键、版本化中间产物和发布前当前版本检查，外部对象副作用不加入 SQL 事务
- [ ] T106 [US4] 在 `backend/app/application/indexing.py` 实现 IndexVersion ID 幂等构建、冻结输入重读、完整 Manifest 后 READY、条件激活和旧 Worker fencing，部分失败不影响旧 ACTIVE
- [ ] T107 [US4] 在 `backend/app/application/chat.py` 实现 ChatRun ID 幂等、执行租约保护和完成事务，答案、`answer.completed`、`run.completed` 与终态一致提交，重复执行不得产生交错 SSE
- [ ] T108 [US4] 在 `backend/app/infrastructure/cleanup.py` 实现超过安全窗口且未被数据库引用的对象/向量/词法孤儿清理，禁止回收已发布或仍被 Manifest 引用的产物
- [ ] T109 [US4] 在 `backend/app/infrastructure/observability.py` 为每次任务状态变化增加 event_id、job_type、aggregate_id、workspace_id、attempt、trace_id、耗时和机器可读错误码，禁止记录秘密或完整 Prompt

**Checkpoint**: User Story 4 可按上述 Independent Test 单独验收，并必须通过既有公开契约回归。

---

## Phase 7: User Story 5 - 兼容地升级数据与部署 (Priority: P3)

**Goal**: 通过 Expand、Backfill、兼容读写和后续独立 Contract 完成数据及部署升级，避免强制全量重建。

**Independent Test**: 在匿名生产形态 SQLite/PostgreSQL 副本上执行迁移、旧数据问答、A/B 回滚、Worker 滚动排空和前滚修复，历史 Citation/Vector/Manifest 始终可读。

### Tests for User Story 5（先编写并确认失败）

- [ ] T110 [P] [US5] 在 `tests/platform/integration/test_rag_migrations.py` 覆盖 Legacy/Phase B 部分唯一约束、NULL 行为、每 KB 最多一个 ACTIVE、旧数据兼容读取和禁止已发布 Legacy Chunk 原地替换
- [ ] T111 [P] [US5] 在 `tests/platform/integration/test_index_ownership_isolation.py` 验证同一 CanonicalDocument 的两种切块配置在 Chunk、向量、词法、Manifest 和水化上完全隔离，并覆盖反复激活/回滚
- [ ] T112 [P] [US5] 在 `tests/platform/contract/test_rolling_compatibility.py` 验证旧 API/Worker 与新读写路径在排空窗口内兼容，旧 Worker 不覆盖更新版本且无需前端同步修改

### Implementation for User Story 5

- [ ] T113 [US5] 在 `backend/app/migrations/versions/20261201_0004_chunk_index_ownership.py` 增加可空 `chunks.index_version_id` 与当前阶段的部分唯一索引：Legacy 为 `(document_version_id, ordinal)` 且 `index_version_id IS NULL`，Phase B 为 `(index_version_id, document_version_id, ordinal)` 且 `index_version_id IS NOT NULL`，并保证每 KB 最多一个 ACTIVE；Phase C 引入 `chunk_set_id` 时必须按 T121 原子替换谓词
- [ ] T114 [US5] 在 `scripts/migrate_rag_index_inputs.py` 从可信 Manifest Backfill IndexVersionSource 并标记 `legacy_observed`，缺失输入的 BUILDING 索引进入重建流程，不得按当前文档猜测历史快照或强制全量迁移
- [ ] T115 [US5] 在 `backend/app/domain/models.py` 为 Chunk 增加可空索引所有权及不变量；Phase B 新 Chunk 确定性 ID 包含 IndexVersion、DocumentVersion、Chunker hash、Ordinal 和文本 hash，且不对 `canonical_hash/chunk_hash` 建全局唯一
- [ ] T116 [US5] 在 `backend/app/infrastructure/database.py` 和 `backend/app/infrastructure/repositories.py` 实现兼容读写、按 IndexVersion 查询/替换/删除/水化及并发激活，历史共享 Chunk 不强行归属某一个索引
- [ ] T117 [US5] 在 `deploy/compose.yaml` 配置 API/Worker 独立滚动升级、旧 Worker 排空和健康检查顺序，启用索引直属 Chunk 前保持旧激活索引可读
- [ ] T118 [US5] 在 `scripts/validate_rag_migration.py` 实现匿名副本的 upgrade/current、Backfill、兼容问答、回滚/前滚和 SQLite/PostgreSQL 并发检查，禁止全库 `drop_all()`
- [ ] T119 [US5] 在 `docs/operations/rag-migration-runbook.md` 记录 Expand→Backfill→兼容读写→排空 Worker→启用索引直属 Chunk→独立 Contract 的迁移、回滚、恢复和验证步骤
- [ ] T120 [US5] 在 `docs/architecture/chunkset-decision.md` 记录 Phase C 门禁：仅一个 IndexVersion 同时包含 main/QA/parent-child 等多套 Chunk，或切块集合需要独立构建/校验/清理/重试生命周期时触发；跨索引复用不在当前模型内
- [ ] T121 [US5] 仅当 `docs/architecture/chunkset-decision.md` 明确触发 Phase C 时，在 `backend/app/migrations/versions/20261201_0005_optional_chunk_sets.py` 增加可空 `chunk_set_id` 和 IndexVersion 1—N ChunkSet，保证 `(index_version_id, kind)` 唯一，并将 Legacy 约束改为 `(document_version_id, ordinal)` 且 `index_version_id IS NULL AND chunk_set_id IS NULL`、Phase B 约束改为 `(index_version_id, document_version_id, ordinal)` 且 `index_version_id IS NOT NULL AND chunk_set_id IS NULL`、Phase C 约束设为 `(chunk_set_id, document_version_id, ordinal)` 且 `chunk_set_id IS NOT NULL`；未触发则在决策文档记录不实施且不创建该迁移

**Checkpoint**: User Story 5 可按上述 Independent Test 单独验收，并必须通过既有公开契约回归。

---

## Phase 8: Polish & Cross-Cutting Concerns

**Purpose**: 完成文档、质量对照、可选增强门禁和全量验证证据。

- [ ] T122 [P] 更新 `docs/architecture/rag-framework.md`，说明模块依赖、四条 Pipeline、Standard/Adaptive 组合、Chunk Phase A/B/C 和存储职责，并与实际目录保持一致
- [ ] T123 [P] 编写 `docs/development/rag-component-guide.md`，给出组件注册、配置 Schema、Fake 契约测试、Trace 和替换步骤，不包含具体秘密或模型密钥
- [ ] T124 [P] 在 `.env.platform.example` 和 `docs/configuration.md` 记录所有新增环境变量、默认值、生产秘密机制及显式降级开关，`AUTH_MODE=dev` 仅用于本地
- [ ] T125 使用 `scripts/evaluate_adaptive_rag_domain.py` 和固定基线生成 `reports/backend_refactor/quality-comparison.json`，量化解析成功率、检索 Recall、路由、引用正确率、错误率、Pipeline 延迟和模型调用量并评审退化
- [ ] T126 [P] 在 `docs/architecture/optional-rag-enhancements.md` 分别记录 QA 双路召回、small-to-big、Elasticsearch、Plan-and-Solve 的 ADR/质量成本门禁；无已批准 ADR 和对照收益不得实现
- [ ] T127 运行 pytest、Ruff、Import Linter、前端测试与构建，将实际命令、结果和未运行项写入 `reports/backend_refactor/static-checks.md`，不得删除或弱化既有测试
- [ ] T128 按 `specs/backend-refactor/quickstart.md` 执行组件、四条 Pipeline、API/SSE/授权、真实基础设施、故障恢复、迁移和端到端验证，并在 `reports/backend_refactor/convergence.md` 记录迁移、配置、质量对照及所有未运行项

---

## Dependencies & Execution Order

### Phase and Story Dependencies

```text
Setup → Foundational → US1（组件端口与替换）→ US2（四条 Pipeline）
                                  ├──────────────→ US4 通用可靠性实现
US1 + US2 → US3（Workflow 收敛）────────────────→ US4 各任务集成验收
US2 + US4（US3 建议完成）→ US5（数据/部署迁移）→ Polish
```

- **US1**: 仅依赖 Foundational，是建议 MVP；可在同一用例独立替换组件。
- **US2**: 依赖 US1 的端口和适配器；四个 Pipeline 使用已完成的共同契约，不能绕过端口另建实现。
- **US3**: 依赖 US2 的 Retrieval/Generation Pipeline；Standard 与 Adaptive 可共享 Fake 独立验收。
- **US4**: Outbox/JobExecution 通用部分可在 Foundational 后并行开发；修改 knowledge/indexing/chat 的最终集成必须等待对应 US2/US3 任务完成，避免写集冲突。
- **US5**: 依赖 US2 的索引行为和 US4 的 Worker 安全语义；Phase C ChunkSet 是条件任务，未触发决策门禁时明确不实施。
- **Polish**: 依赖本次交付选择的全部故事完成；可选增强不阻塞主重构收敛。

### Within Each Story

- 先执行该故事的 Tests 任务并确认失败，再执行实现任务。
- DTO/端口先于适配器，Pipeline 先于 Application 集成，数据 Expand 先于 Backfill 和新读写。
- 同一文件的后续任务不得与前置任务并行；跨故事并行必须先确认上述写集限制。

## Parallel Execution Examples

### User Story 1

```text
并行编写不同组件契约测试：T020、T021、T022、T023、T024、T025。
注册表完成后并行适配不同基础设施文件：T030、T031、T032、T033、T034、T035、T036、T037。
```

### User Story 2

```text
并行准备四条 Pipeline 与组合测试：T040、T041、T042、T043、T044。
Metadata/Normalizer 可并行：T047、T048；Chunker/Enricher/Writer/Manifest 在契约稳定后并行：T055、T056、T057、T058。
Dense/Lexical/Hybrid/PostProcessor 可并行：T063、T064、T065、T066；Context/Prompt/Generator/Citation 可并行：T068、T069、T070、T071。
```

### User Story 3

```text
并行准备 Standard、Adaptive、Tree 测试：T080、T081、T082。
共同 Runtime 完成后并行改造 retrieval、tree、model 适配：T086、T087、T088。
```

### User Story 4

```text
并行准备 Outbox、Ingestion、Index、Chat 故障测试：T093、T094、T095、T096。
通用 Job 底座与已完成故事的应用处理器可分批并行，但不得同时修改同一个 application 文件。
```

### User Story 5

```text
并行准备迁移、索引隔离和滚动兼容测试：T110、T111、T112。
文档决策 T120 可与隔离环境验证脚本 T118 并行；条件迁移 T121 必须等待 T120 决策。
```

## Implementation Strategy

### MVP First（User Story 1）

1. 完成 Phase 1 基线与 Phase 2 共享底座。
2. 完成 US1 的组件端口、注册表、适配器与 Fake 替换。
3. 在 US1 Checkpoint 独立验证公开 API、权限和组件替换，形成可演示 MVP。
4. 首个完整 RAG 垂直增量继续交付同为 P1 的 US2，再考虑生产切换。

### Incremental Delivery

1. US1：组件可替换，公开消费者无感。
2. US2：依次交付 Ingestion、Indexing、Retrieval、Generation，并在每个子切片后运行现有回归。
3. US3：Standard 默认行为不变，再收敛 Adaptive 路由和 Tree 证据。
4. US4：故障注入证明任务可靠性，不以单元成功替代崩溃恢复证据。
5. US5：匿名副本迁移与滚动部署通过后，才启用新生产读写；ChunkSet 未触发则不实施。

## Notes

- 不默认引入微服务、Django/LlamaIndex、Kafka、Elasticsearch、通用 DAG/Event Sourcing。
- small-to-big、QA 双路召回、ES、Plan-and-Solve 只能经独立 ADR 和质量/成本对照后另立实现任务。
- 每个完成报告必须列出实际运行的检查、未运行项、迁移和配置变化。
- 建议在逻辑任务组完成后提交小步变更；不得提交 `.env`、凭据、数据库/WAL 或运行时索引。
