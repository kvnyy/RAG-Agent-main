# 异步任务与消息契约

## 消息信封

所有内部任务使用版本化信封，业务载荷保持独立：

```json
{
  "schema_version": "1.0",
  "event_id": "out_...",
  "event_type": "ingest_document | build_index | chat_run",
  "idempotency_key": "稳定业务键",
  "workspace_id": "workspace-...",
  "aggregate_type": "document | index_version | chat_run",
  "aggregate_id": "...",
  "trace_id": "...",
  "occurred_at": "RFC3339 UTC",
  "payload": {}
}
```

`workspace_id` 用于授权和运维关联，不得替代 Worker 对聚合及当前状态的重新校验。

## 投递语义

- 采用 **至少一次投递 + 幂等消费**；不宣称端到端恰好一次。
- 业务记录与 Outbox 记录在同一数据库事务提交。
- 发布者使用租约、退避和最大尝试次数；消息被分发器接受后才标记 Outbox 已发布。
- 消费者创建唯一 `JobExecution`，使用租约和心跳防止长期重复执行。
- 过期租约可恢复，但旧执行者提交结果前必须校验执行版本/fencing token。
- 可重试错误与永久错误分开；永久错误进入明确的失败/需干预状态，不无限重试。

## 各任务幂等规则

| 任务 | 稳定业务键 | 重复/恢复行为 |
|---|---|---|
| `ingest_document` | 文档版本 + 解析配置哈希 | 已完成则退出；中间产物使用版本化键；发布 READY 前校验当前版本 |
| `build_index` | IndexVersion ID | 只读取创建时冻结的文档版本与索引配置；写入独立向量命名空间；Manifest 完整后才 READY；激活使用条件更新 |
| `chat_run` | ChatRun ID | 终态退出；运行中通过执行租约保护；完成状态、答案和完成事件原子提交 |

## 外部副作用

- 数据库、MinIO、Qdrant、Redis 与模型服务之间不使用假定的原子事务。
- 对象和向量使用可识别的版本键；未发布产物由清理任务回收。
- 模型调用设置超时和有限重试；生成中的重复执行不得向用户形成相互交错的 SSE 流。
- 清理任务只回收超过安全窗口且未被数据库引用的产物。

## 可观测字段

每次状态变化记录 `event_id`、`job_type`、`aggregate_id`、`workspace_id`、`attempt`、`trace_id`、耗时和机器可读错误码。日志不记录 API Key、完整文档内容或敏感 Prompt。
