# RAG 数据与滚动发布 Runbook

## 前置条件

- 备份关系库、Object Storage、Qdrant/Memory Vector 与 BM25；恢复演练必须先通过。
- 只在匿名、隔离副本上演练；禁止 `Base.metadata.drop_all()` 或清空开发/生产库。
- 固定旧版本与目标版本制品摘要，记录当前 ACTIVE IndexVersion。数据库 Expand 可独立前滚，代码回滚不能等同于数据回滚。

## 1. Expand 与副本验证

SQLite 使用在线 backup 创建副本（不会修改源库）：

```powershell
python scripts/validate_rag_migration.py `
  --sqlite-source-url sqlite:///D:/path/to/platform.db `
  --copy-to D:/path/to/isolated-copy.db `
  --confirm-isolated-copy --run-contract-tests `
  --out reports/backend_refactor/migration-validation.json
```

PostgreSQL 先由 DBA 恢复匿名副本，再传 `--database-url postgresql+psycopg://.../copy`。脚本执行 `upgrade head`、`current`、可信 Manifest Backfill、无 Phase B 数据时的 `0003 → head` 回滚/前滚，以及并发激活唯一约束检查。已有索引直属 Chunk 时会拒绝 Contract 数据回滚并记录警告。

生产 Expand：

```powershell
python -m alembic -c backend/alembic.ini upgrade head
python -m alembic -c backend/alembic.ini current
python scripts/migrate_rag_index_inputs.py --database-url $env:DATABASE_URL
python scripts/migrate_rag_index_inputs.py --database-url $env:DATABASE_URL --apply
```

Backfill 只接受文档集合、Canonical hash、Profile 与 input hash 自洽且仍指向原 DocumentVersion 的 Manifest，标记 `legacy_observed`。缺可信输入的 BUILDING 索引变为 FAILED，错误要求重建；READY/ACTIVE 缺数据不会被猜测或强制全量迁移。

## 2. 兼容读写与独立滚动

1. 先部署支持新旧两种 Chunk 的 API/Worker，但保持所有 Index Profile 的 `index_ownership_enabled=false`。Legacy 共享 Chunk 和已激活索引继续读写。
2. API、Worker 在 Compose 中是独立服务；先滚动 API，确认 `/api/v1/health/live`、`/health/ready`、上传、问答、SSE 重放正常。
3. 单独更新 Worker。停止旧 Worker 时使用 Celery warm shutdown 并等待任务结束：`docker compose -f deploy/compose.yaml stop -t 180 worker`；`stop_grace_period=180s` 与 `task_acks_late=true` 配合，确认 active/reserved 均为 0 后再启动新 Worker。
4. 查看 JobExecution/Outbox 是否存在过期租约、retry_scheduled 或 permanent failure。不要强制删除消息；让恢复机制接管或按错误码处置。

## 3. 启用 Phase B

仅当副本验证和排空完成：为新 Index Profile 显式设置 `index_ownership_enabled=true`；需要不同切块时同时设置 `allow_multiple_configurations=true`。每个 Profile 创建新 IndexVersion，不要修改已有构建的冻结快照。构建会读取冻结 CanonicalDocument，重新切块并写独立 DB/Vector/BM25/Manifest，旧 ACTIVE 在新版本完整 READY 前不变。

验证两索引 Chunk ID 不相交、三种产物计数一致、Embedding 维度一致、激活/回滚后的 Citation 属于当前 IndexVersion，再切换少量知识库。Phase B 就绪前不要运行旧 Worker，避免旧 `replace_chunks()` 语义参与新构建。

## 4. 回滚与恢复

- **应用回滚**：停止新任务，回滚 API/Worker 到支持 Phase B 读取的版本；激活旧 READY/SUPERSEDED IndexVersion。新旧产物按 IndexVersion 隔离，无需搬 Chunk。
- **索引回滚**：通过现有 activate/rollback API 激活旧版本；不得直接改多条 ACTIVE 状态。数据库部分唯一索引保证每 KB 最多一个 ACTIVE。
- **Schema Contract**：`0004 → 0003` 只允许在确认不存在任何 `index_version_id IS NOT NULL` Chunk 时执行；有 Phase B 数据则保留 Expand Schema，仅回滚应用和激活指针。
- **构建失败**：BUILDING/FAILED 的索引直属 Chunk 和外部产物可重试替换；READY/ACTIVE/SUPERSEDED Chunk 不可变。孤儿清理由保守清理器处理，禁止按当前文档猜历史输入。

## 5. 完成判据

保存 Alembic current、Backfill 报告、API/Worker 健康、兼容问答与授权、SSE 重放、故障恢复、A/B 回滚、PostgreSQL 并发检查结果。SQLite 结果不能替代 PostgreSQL/MinIO/Qdrant/Redis 真实基础设施验收。
