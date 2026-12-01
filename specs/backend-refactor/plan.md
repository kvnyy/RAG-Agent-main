# Implementation Plan: 模块化 RAG 后端渐进式重构

**Branch**: `backend-refactor`（Spec Kit 规划标识；未创建 Git 分支） | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

**Input**: `/specs/backend-refactor/spec.md`，按四条 RAG Pipeline 和独立模型/存储端口重新生成。

## Summary

保留 FastAPI 模块化单体及公开 API，将后端整理为“应用用例 + 独立 RAG 子框架 + 基础设施适配器”。RAG 子框架以四条 Pipeline 为核心：知识录入产出 CanonicalDocument，知识索引产出不可变 Manifest，知识检索产出 EvidenceSet，知识生成产出带实际证据关系的 GenerationResult。Standard 与 Adaptive RAG 复用同一组件、模型和存储契约。先建立平台事务/任务安全与兼容基线，再按 Ingestion、Indexing、Retrieval、Generation 垂直切片迁移；不一次性移动全部文件，不强制引入 ChunkSet、ES、Kafka 或 DAG。

## Technical Context

**Language/Version**: Python >=3.11,<3.13；TypeScript/React 前端作为兼容 API 消费者

**Primary Dependencies**: FastAPI、Pydantic 2、SQLAlchemy 2、Alembic、Celery、Redis、Qdrant、MinIO、OpenAI-compatible SDK；pytest、Ruff、Import Linter

**Storage**: SQLite/PostgreSQL（Doc/Run/Config）、Local/MinIO（Raw/Canonical Object）、BM25（Lexical，ES 可选）、Memory/Qdrant（Vector）

**Testing**: 组件契约、黄金文件、Pipeline 单元、API/SSE/授权契约、Compose 真实基础设施、任务故障注入、RAG 质量/性能对照

**Target Platform**: Windows 开发、Linux Docker Compose；API 与 Worker 独立进程

**Project Type**: Web 后端模块化单体 + 异步 Worker + 框架无关 RAG 子框架

**Performance Goals**: 切换前记录各 Pipeline、组件、存储与模型基线；区分平台、检索和外部模型耗时，无证据不设置虚构吞吐目标

**Constraints**: `rag/` 不依赖 API/Application/Infrastructure/Bootstrap/具体 SDK；未评审不得破坏公开 API/SSE/授权；索引与运行配置可复现；Citation 必须来自实际使用证据

**Scale/Scope**: 整个 `backend/app/`，按可独立部署的垂直切片交付；不以新服务或全量数据重建为默认产出

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

### Phase 0 前检查

- **I. Layered Architecture and Compatibility — PASS**: 保持 `backend/app/` 和公开契约；新增 `rag/` 使依赖更严格。
- **II. Evidence, Isolation, Configuration Integrity — PASS**: Scope/IndexFilter、EvidenceSet、used_evidence_ids、冻结输入和 Manifest 均为核心契约。
- **III. Change-Focused Verification — PASS**: 每种端口、每条 Pipeline、授权和故障路径均有独立验证。
- **IV. Explicit Contracts and Typed Interfaces — PASS**: 数据、组件、模型、存储和事件均有版本化契约。
- **V. Simple, Observable, Reviewable — PASS**: 不默认增加微服务、ES、Kafka、DAG；ChunkSet 延迟到有实际需求时。
- **Technical/Security — PASS**: Python/Ruff、秘密保护、显式迁移、配置与环境文档要求保留。

**已知治理文档差异**: 当前没有 `backend/src/`，Legacy 实际由 `backend/app/api/legacy.py` 提供。保持现有公开行为，治理措辞另行修订，不在重构中暗改。

**Gate result: PASS，无需违规豁免。**

## Project Structure

### Documentation (this feature)

```text
specs/backend-refactor/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/
│   ├── api-compatibility.md
│   ├── async-jobs.md
│   ├── backend-boundaries.md
│   ├── rag-framework.md
│   ├── rag-pipelines.md
│   └── rag-workflow.md
└── tasks.md                 # 由 $speckit-tasks 生成的依赖有序执行任务清单
```

### Source Code (repository root)

```text
backend/app/
├── api/                         # HTTP/SSE/DTO/认证，不接触 RAG 内部组件
├── application/
│   ├── knowledge/               # 知识录入用例、权限、事务与任务
│   ├── indexing/                # 索引创建、构建、激活与回滚用例
│   ├── chat/                    # 问答运行、查询、事件与反馈用例
│   ├── configuration/           # Profile、组件配置解析与快照
│   ├── operations/              # 显式任务处理器
│   └── ports/                   # UoW、业务 Repository、Job、Auth 等
│
├── rag/                         # 框架无关 RAG 子框架
│   ├── contracts/
│   │   ├── documents.py         # Raw/Parsed/Canonical/Block
│   │   ├── indexing.py          # IndexInput/ChunkDraft/Manifest
│   │   ├── retrieval.py         # QueryContext/Plan/Candidate/EvidenceSet
│   │   ├── generation.py        # GenerationRequest/Result/Citation
│   │   ├── components.py        # ComponentDescriptor 与组件端口
│   │   ├── models.py            # Chat/Embedding/Reranker
│   │   └── stores.py            # RAG DocumentRead/Lexical/Vector ports
│   ├── ingestion/
│   │   ├── readers/
│   │   ├── parsers/
│   │   ├── metadata/
│   │   ├── normalizers/
│   │   └── pipeline.py
│   ├── indexing/
│   │   ├── chunkers/
│   │   ├── enrichers/
│   │   ├── writers/
│   │   ├── manifests/
│   │   └── pipeline.py
│   ├── retrieval/
│   │   ├── preprocessors/
│   │   ├── retrievers/
│   │   ├── postprocessors/
│   │   └── pipeline.py
│   ├── generation/
│   │   ├── context/
│   │   ├── prompts/
│   │   ├── generators/
│   │   ├── citations/
│   │   └── pipeline.py
│   └── workflows/
│       ├── runtime.py           # WorkflowRuntime/Catalog、PipelineBuilder
│       └── standard.py
│
├── adaptive_rag/                # 五维分类、路由、Tree/MCTS；调用 rag 契约
├── plugins/                     # 自定义组件与 legal_lease_risk 等领域包
├── infrastructure/
│   ├── persistence/             # ORM、分聚合 Repository、UoW、迁移适配
│   ├── documents/               # 文件/对象存储、具体 Reader/Parser 适配
│   ├── models/                  # Chat/Embedding/Reranker 适配
│   ├── retrieval/               # Qdrant/Memory/BM25；ES 仅按需
│   ├── jobs/                    # Outbox、Celery/本地分发、执行租约
│   └── observability/           # 结构化日志、指标、Trace
├── bootstrap/                   # Settings、注册表、Container、生命周期
├── migrations/
└── main.py

tests/platform/
├── components/                  # 目标：通用组件契约套件
├── pipelines/                   # 目标：四条 Pipeline 独立测试
├── contract/                    # API/SSE/Legacy/授权
├── integration/                 # 真实 PostgreSQL/Qdrant/MinIO/Celery
├── fault_injection/             # 崩溃、重复、租约、部分副作用
├── evaluation/                  # 检索、引用、延迟、成本
└── test_*.py                    # 现有测试保留
```

**Structure Decision**: 先创建 contracts 与兼容适配器，再随用例迁移建立 Pipeline 包。禁止一次性全仓库移动；每个目录必须对应已实施的组件或用例。

## Phase 0：研究与基线

研究结论见 [research.md](research.md)。实施前形成：

1. OpenAPI、SSE、Legacy、角色/用户/工作区权限基线。
2. 当前解析、Chunk、索引、检索、生成数据样例与组件调用图。
3. 固定文档/问题集的结构解析、检索、引用、延迟和模型用量基线。
4. 当前 Outbox、事务、Worker、Migration 故障窗口和匿名生产形态数据副本。
5. 旧 Chunk/Citation/Vector Point/Manifest 的 ID 与兼容关系清单。

**退出条件**：契约可重复生成，现有测试未削弱，后续每个组件和 Pipeline 有可比较输入输出。

## Phase 1：设计契约

- [数据模型](data-model.md)：运行时实体、持久化实体、Chunk 所有权与状态机。
- [依赖边界](contracts/backend-boundaries.md)：允许依赖与注册/装配规则。
- [RAG Framework](contracts/rag-framework.md)：组件、数据、模型与存储端口。
- [四条 Pipeline](contracts/rag-pipelines.md)：知识录入、索引、检索、生成。
- [Workflow](contracts/rag-workflow.md)：Standard 与 Adaptive 复用关系。
- [API/SSE](contracts/api-compatibility.md) 与 [异步任务](contracts/async-jobs.md)：兼容和可靠性约束。
- [Quickstart](quickstart.md)：可执行验证场景。

## 增量交付顺序

### Slice 0：平台安全底座

- 冻结 API/SSE/Legacy/权限契约，明确 Run/SSE 用户可见性。
- API 业务路径移除具体 Repository；引入 UoW、显式 Alembic、业务记录与 Outbox 同事务。
- 增加版本化任务信封、幂等、租约、重试和恢复；生产使用独立 Worker。
- 建立统一 Component Trace 字段及 Pipeline/Run/Job 关联 ID。

**退出条件**：公开契约无未评审变化；关键崩溃/重复测试通过；后续 Pipeline 可复用安全底座。

### Slice 1：RAG Contracts + 知识录入

- 创建 `rag/contracts`，实现 RawDocument、ParsedDocument、DocumentBlock、CanonicalDocument。
- 抽取 Reader、Parser、MetadataExtractor、DocumentNormalizer；先适配现有解析实现和对象存储。
- IngestionPipeline 只产出 CanonicalDocument，不生成 Embedding/索引。
- CanonicalDocument 复用 `parsed_key` 与 DocumentVersion；旧文本和旧 Worker 保持兼容。
- 旧 Chunker 调用及公开 Document 状态映射暂时保留在兼容路径，此切片不启用多种切块配置，也不提前暴露 READY；已被索引、向量或 Citation 引用的 Legacy Chunk 禁止原地替换。

**退出条件**：黄金文件结构/元数据测试通过；旧上传 API 和状态兼容；录入不触发索引副作用。

### Slice 2：知识索引与 Chunk 所有权

- 冻结 IndexVersion 的 DocumentVersion IDs、Canonical hash 和完整 IndexProfile。
- 抽取 Chunker、ChunkMetadataEnricher、IndexWriter、ManifestBuilder。
- 在支持不同索引切块配置之前，先给新 Chunk 增加 `index_version_id` 或等价索引所有权；旧共享 Chunk 只读兼容。
- 新旧读取/替换/删除严格按所有权隔离；已发布 Legacy Chunk 不可变，并分别建立 Legacy/Phase B/Phase C 部分唯一约束。
- Vector/Lexical 写独立命名空间，Manifest 全量校验后 READY，原子激活。
- 仅在需要多套 main/QA/parent-child Chunk 或独立生命周期时引入 ChunkSet；跨索引复用不在当前所有权模型内。

**退出条件**：同一 CanonicalDocument 可安全构建不同配置索引（启用索引直属 Chunk 后）；A/B 激活与回滚水化正确；失败不影响旧索引。

### Slice 3：知识检索与召回前后处理

- 建立 QueryContext、RetrievalPlan、EvidenceCandidate、EvidenceSet。
- 抽取 Scope/IndexFilter 解析，Standard 与 Adaptive 强制复用。
- 将改写/拆解/路由/过滤放入 PreProcessor；Dense/BM25/Hybrid 等放入 Retriever。
- 将 RRF、去重、重排、阈值和候选数量控制放入受控 PostProcessor 顺序，并建立 expand/candidate_limit 契约；最终 Token 截断只由 ContextBuilder 负责。small-to-big 的具体实现留到可选增强阶段。
- LegacyHybridRetriever 声明内部融合能力，避免适配器和 PostProcessor 重复 RRF。
- 先适配当前行为，不同时新增 QA 召回或 ES。

**退出条件**：固定候选的融合/重排/过滤及 expand/candidate_limit 契约测试通过；所有 Retriever 应用 ResolvedScope；Standard/Adaptive 不再复制范围解析。

### Slice 4：知识生成与模型解耦

- 建立 ContextBuilder、PromptBuilder、AnswerGenerator、AnswerParser、CitationValidator。
- ChatModelPort 表达同步/流式、Usage、Logprobs Capability、超时、取消和预算；移除具体 `.client` 穿透。
- 生成结果返回 `used_evidence_ids`；Tree 返回树路径实际使用证据，Citation 只从该集合生成。
- direct 路径零检索/零引用；生产模型降级 fail-fast 或显式可观测。
- ChatRun 状态、答案和完成事件原子提交，SSE 契约保持兼容。

**退出条件**：Fake 模型契约和流式中断测试通过；所有 Citation 属于实际证据；无具体 SDK 穿透。

### Slice 5：Workflow 收敛与可选增强

- Application 只依赖 WorkflowRuntime/Catalog；Standard 和 Adaptive 由 PipelineBuilder 组合共同组件。
- 旧 RagStage/PluginRegistry 以适配器保留，按兼容窗口移除例外。
- Bella 风格 fast/normal/ultra/deep 映射为配置预设。
- QA 双路召回、RRF 增强、small-to-big、ES 或 Plan-and-Solve 分别通过 ADR 和质量/成本对照决定，不捆绑实施。

**退出条件**：Standard 默认行为无回归，Adaptive 路由/预算/证据正确；无收益增强不进入实现。

### Slice 6：收缩与生产硬化

- 完成 PostgreSQL/Qdrant/MinIO/Celery 矩阵、并发激活、滚动部署和迁移演练。
- 在兼容窗口后移除旧适配器/字段；破坏性变更另立规格。
- 更新架构、配置、组件开发、迁移和运维文档；治理措辞单独修订。

**退出条件**：依赖例外清零或有明确保留理由；全部质量门禁有实际证据；无强制全量重建节点。

## Post-Design Constitution Check

- **兼容与分层**: PASS。RAG 子框架独立，API/应用/适配器边界由自动检查执行。
- **证据与隔离**: PASS。统一 Scope/IndexFilter、EvidenceSet、used_evidence_ids 和 Manifest。
- **测试**: PASS。组件、Pipeline、契约、真实基础设施、授权、故障与质量分层验证。
- **类型与协议**: PASS。所有跨组件数据与配置具有显式类型和版本。
- **简单与可观测**: PASS。ChunkSet/ES/Kafka/DAG 均为有条件决策，Trace 覆盖组件和任务。
- **迁移与安全**: PASS。Expand/Backfill/兼容读取/后续 Contract，秘密和权限约束保留。

**Final gate result: PASS。**

行为修复注意事项：Index 输入漂移、Tree 引用、Run 可见性、模型静默降级及 Chunk 所有权隔离分别验收，不借“纯重构”名义静默改变。

## Complexity Tracking

无违规豁免。`rag/` 的额外层次用于已确认的职责混杂；ChunkSet 等可选项未被预设为必做复杂度。







