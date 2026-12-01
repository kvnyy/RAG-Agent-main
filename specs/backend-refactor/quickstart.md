# Quickstart：模块化 RAG 后端重构验证指南

本指南是目标验证流程。`components/`、`pipelines/`、`contract/`、`integration/`、`fault_injection/` 等测试目录在对应切片创建前不存在；缺失必须报告，不能视为通过。

## 1. 准备

```powershell
python -m pip install -r backend\requirements-dev.txt
python -m alembic -c backend\alembic.ini upgrade head
```

真实基础设施验证：

```powershell
docker compose --env-file .env -f deploy\compose.yaml up -d postgres qdrant redis minio
```

使用 `.env.platform.example` 准备配置，不提交 `.env`、密钥、数据库、WAL 或运行索引。

## 2. 设计入口

- [实施计划](plan.md)
- [研究决策](research.md)
- [数据模型](data-model.md)
- [依赖边界](contracts/backend-boundaries.md)
- [组件/模型/存储契约](contracts/rag-framework.md)
- [四条 Pipeline](contracts/rag-pipelines.md)
- [Standard/Adaptive Workflow](contracts/rag-workflow.md)
- [API/SSE 兼容](contracts/api-compatibility.md)
- [异步任务](contracts/async-jobs.md)

## 3. 每个切片的静态与现有回归门禁

```powershell
python -m pytest
python -m ruff check backend\app tests\platform scripts\migrate_legal_pack.py --config backend\pyproject.toml
lint-imports backend\pyproject.toml
```

检查：

- `rag/` 未导入 API、Application、Infrastructure、Bootstrap、具体插件或 SDK。
- Application/API 未绕过端口访问具体 Repository、模型或存储。
- Domain 未反向依赖 RAG；旧 RagState/Stage 只通过兼容适配器保留。
- 现有测试未删除、跳过或放宽断言。

## 4. 组件通用契约

对应切片创建套件后运行：

```powershell
python -m pytest tests\platform\components -q
```

每种实现必须通过所属 Kind 的通用套件：

- Reader：来源元数据、流关闭、大文件、读取失败。
- Parser：结构块、页码/章节、Parser 版本、空内容、未知格式。
- MetadataExtractor：确定性输出、可选 LLM 降级 Trace、不修改原文。
- Chunker：顺序、重叠、来源位置、固定输入的确定性。
- PreProcessor：RetrievalPlan Schema、ResolvedScope 不被扩大。
- Retriever：IndexFilter 应用、Candidate Provenance、空结果和超时。
- PostProcessor：声明阶段、输入前置条件、融合/重排/过滤/扩展。
- Generator：只调用 ChatModelPort，支持超时/取消和结构化错误。
- Chat/Embedding/Reranker：模型标识、批量顺序、Usage、维度/分数语义。
- Store：版本命名空间、过滤、删除隔离、健康检查和错误映射。

未知 Kind、重复注册、契约不兼容和关键配置错误必须构建失败。

## 5. 四条 Pipeline 独立验证

```powershell
python -m pytest tests\platform\pipelines -q
```

### 知识录入

1. 使用黄金 PDF/DOCX/MD/HTML/CSV/XLSX，验证 Raw→Parsed→Canonical。
2. 验证 CanonicalDocument 不包含向量、分数或 Citation。
3. 验证 READY 只表示规范文档可用，未写 Vector/Lexical Index。
4. 验证空解析、未知格式、Parser 超时和 Metadata 降级。

### 知识索引

1. 创建后修改文档和 Profile，冻结 IndexInput 不变化。
2. Phase A 共享 Chunk 下不启用多种切块配置。
3. Phase B 使用两种切块配置构建同一 CanonicalDocument，验证索引直属 Chunk、向量、词法文档和 Manifest 隔离。
4. A/B 索引反复激活/回滚，水化结果始终对应当前 IndexVersion。
5. Chunk、向量、词法数量或 Embedding 维度不一致时禁止 READY。
6. 只有多套切块或独立生命周期需求成立时才验证 Phase C ChunkSet。
7. 已发布 Legacy Chunk 被重新切块时保持不变；验证 Legacy/Phase B/Phase C 各自部分唯一约束及 main/QA ordinal 隔离。

### 知识检索

1. Application/ScopeResolver 生成 ResolvedScope，Retriever 不查询 Repository 决定权限。
2. 验证 Dense/BM25/Hybrid Candidate 都携带来源和 Provenance。
3. 验证 `fuse -> rank -> filter -> expand -> candidate_limit` 顺序。
4. LegacyHybridRetriever 已融合时不得再次执行同一 RRF。
5. 验证空证据、部分 Retriever 超时和显式降级。
6. 验证 PostProcessor 不做最终 Prompt Token 截断。

### 知识生成

1. ContextBuilder 独占最终 Token 计量、截断和 `context_evidence_ids`。
2. 使用 Fake ChatModel 验证同步、流式、中断、超时、Usage 和取消。
3. GenerationResult 的 `used_evidence_ids` 必须是实际上下文证据子集。
4. 所有 Citation 均属于 `used_evidence_ids`；direct 路径 Citation 为空。
5. Tree 引用来自树路径实际使用证据，不得从全部候选补选。

## 6. Standard 与 Adaptive Workflow

验证：

- Standard 使用共同组件适配旧 `standard_v1` 配置，公开行为无回归。
- Adaptive 全部维度/路由组合、direct 零检索、单跳、多跳和预算终止。
- 两种 Workflow 共用 ResolvedScope、Retriever、PostProcessor、Generator 和模型端口。
- Application 不直接实例化 AdaptiveRagExecutor 或具体 PluginRegistry。
- 旧 RagStage/快照可通过兼容适配器执行。

## 7. API、授权与 SSE 契约

```powershell
python -m pytest tests\platform\contract -q
```

覆盖公开路由、状态码、响应 Schema、Legacy 实际行为、未认证、角色不足、跨工作区、同工作区跨用户 Run/SSE、已删除文档、未激活索引和 `Last-Event-ID` 重放。内部 Pipeline 变化不得要求前端同步修改。

## 8. 真实基础设施与故障恢复

```powershell
python -m pytest tests\platform\integration -m integration -q
python -m pytest tests\platform\fault_injection -q
```

只在隔离测试资源上运行，覆盖：

- PostgreSQL 事务/回滚、Alembic 和并发激活。
- MinIO 原文/CanonicalDocument 读写和孤儿清理。
- Qdrant Scope/IndexFilter、维度、版本命名空间和水化。
- BM25/可选 ES 与向量产物一致性。
- Celery/Redis 重复投递、broker 故障和恢复。
- 在 Chunk 写入、向量写入、词法写入、Manifest 提交后分别崩溃。
- 租约过期后旧 Worker 提交，以及完成状态与完成事件原子性。

不得对开发或生产数据执行故障注入。

## 9. 数据迁移演练

在匿名生产形态副本上：

```powershell
python -m alembic -c backend\alembic.ini upgrade head
python -m alembic -c backend\alembic.ini current
```

按 Phase A/B/C 验证：

- Legacy Chunk、历史 Citation、Vector Point 和 Manifest 仍可读。
- `legacy_observed` 输入 Backfill 不冒充创建时快照；缺失输入的 BUILDING 索引进入重建流程。
- 旧替换/查询不会删除、改写或混入已发布 Legacy Chunk 和其他索引直属 Chunk。
- SQLite/PostgreSQL 的 NULL、唯一约束和并发行为符合预期。
- 回滚或前滚步骤可执行；不得使用全库 `drop_all()`。

## 10. 质量、性能与端到端冒烟

固定数据、Embedding、模型和配置，比较解析成功率、检索 Recall、路由、引用正确率、错误率、各 Pipeline 延迟和模型调用量。已有 Adaptive 评测：

```powershell
python scripts/evaluate_adaptive_rag_domain.py results/adaptive_rag.json --out reports/adaptive_rag.json
python scripts/evaluate_adaptive_rag_domain.py results/adaptive_rag.json --compare-b results/baseline.json --bootstrap 2000
```

端到端执行：上传→解析 READY→创建/激活索引→检索 EvidenceSet→生成答案/Citation→SSE 重连→Worker 重启恢复。再验证另一工作区/用户不能读取或重放未授权资源。

Bella 风格 QA 召回、small-to-big、ES 或其他增强必须单独提供 ADR 和对照报告；无收益不实施。完成报告列出实际运行命令、结果、未运行项、迁移和配置变化。


