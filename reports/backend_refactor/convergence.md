# 后端重构收敛报告

日期：2026-12-01；对应 `specs/backend-refactor` 的 T001–T128。

## 已交付

- 组件描述、注册与配置校验；Document/Index/Retrieval/Generation 共享契约。
- Ingestion、Indexing、Retrieval、Generation 四条 Pipeline，Standard/Adaptive 共同 WorkflowRuntime。
- ResolvedScope、EvidenceSet/used_evidence_ids/Citation 关系，Tree 终态证据与不可变运行预设。
- Outbox 租约与重试、JobExecution 心跳/fencing/幂等，Chat 原子终态事件和保守清理。
- 冻结 IndexInput、可信 Manifest Backfill、Phase B 索引直属 Chunk、Vector/BM25/Manifest 隔离与 A/B 回滚。
- API/Worker 独立 Compose 健康检查和 Worker warm shutdown 配置；完整迁移 Runbook。
- 架构、组件开发和配置文档；Phase C 与 QA 双路/small-to-big/ES/Plan-and-Solve 的显式门禁。

## Quickstart 对照

| 验收面 | 证据与结果 |
|---|---|
| 组件契约与替换 | 默认 112 项平台测试通过，含 `tests/platform/components`；重复注册、未知配置和 Fake 替换通过 |
| 四条 Pipeline | `tests/platform/pipelines` 通过；空解析、输入漂移、Embedding 数量/维度、检索顺序、Token/Citation 等失败路径通过 |
| Standard / Adaptive | Standard 一次检索/生成；direct/single-hop/tree、预算、证据路径测试通过 |
| API / SSE / 授权 | Contract fixtures、公开 OpenAPI、Legacy 行为、Scope/用户/工作区隔离通过；滚动兼容 2 passed |
| 故障恢复 | Outbox、Ingestion、Index、Chat 故障注入通过；使用本地隔离 Fake/SQLite |
| Phase B 与回滚 | 同一 CanonicalDocument 两种切块产生不相交 Chunk；Vector/BM25 计数、三次激活/回滚及 Citation 所有权通过 |
| 数据迁移 | 临时 SQLite 副本到 `20261201_0004 (head)`，Backfill、回滚/前滚和并发 ACTIVE guard 通过；详见迁移 JSON |
| 端到端冒烟 | 隔离 TestClient 完成上传→READY→索引/激活→问答→Citation；引用 quote 对权威 Chunk 校验为 1.0 |
| 前端 | TypeScript/Vite build 通过；Vitest 无文件，未通过行为测试门禁 |
| 真实基础设施 | **未执行**：Docker Desktop Linux Engine 不可用；Compose 静态 config 通过不代表运行验收 |

## 数据迁移与配置

- 新 head：`20261201_0004`。`0003` 会先确定性重排历史重复 `(run_id, sequence)`，不删除事件。
- Phase A 默认不变。只有新 Profile 显式设置 `index_ownership_enabled=true` 才进入 Phase B；`allow_multiple_configurations` 不允许在共享 Chunk 上使用。
- Backfill 不按当前 KB 文档猜历史输入；缺可信输入的 BUILDING 进入 FAILED/重建提示。已有 Phase B 数据时禁止 Contract Schema 回滚。
- Phase C 决策为“不触发”，未创建 `20261201_0005_optional_chunk_sets.py`。

## 质量对照

`quality-comparison.json` 记录固定离线 baseline/current、两条 Adaptive 契约夹具的 paired evaluation、当前 Standard 端到端指标及命令。固定输入的解析成功率、检索 Recall、Chunk 数和模型调用数没有功能退化；Citation quote 校验为 1.0。Adaptive 数据是契约夹具，不是生产质量证明；微基准时间不设 SLO。

## 剩余外部验收门禁（不是已完成项）

1. 在真实 PostgreSQL 匿名副本重跑迁移、回滚/前滚和并发激活。
2. 启动 MinIO/Qdrant/Redis/Celery，执行独立 API/Worker 滚动、Worker 排空、broker/model/storage 故障与恢复。
3. 为前端补充 Vitest 行为测试，并修复/明确旧 `agent`、`rag` 测试模块的归属后重跑。
4. 用代表性生产语料和固定真实模型配置评估 Adaptive 路由、答案、引用、延迟、Token/成本；有退化则不得发布。
5. 生产发布严格按 `docs/operations/rag-migration-runbook.md`，不得默认打开 Phase B 或执行全库 drop。

因此，本规格的代码与文档任务已收敛，但上述外部环境门禁仍需在目标部署环境完成后才能宣称生产验收通过。
