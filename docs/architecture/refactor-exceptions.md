# RAG 重构迁移期依赖例外登记

| 文件 | 所有者 | 建立原因 | 当前例外 | 移除切片 |
|---|---|---|---|---|
| `backend/app/plugins/registry.py` | Platform | 保留旧 `RagStage` 消费者 | 旧通用阶段注册表与新细粒度注册表并存 | Slice 5 兼容窗口结束后 |
| `backend/app/plugins/registry.py` | Plugins | 保持已持久化旧工作流快照可执行 | `LegacyWorkflowAdapter` 仅承接旧 `RagStage` 定义；Standard/Adaptive 不经过该入口 | Slice 6 独立 Contract |
| `backend/app/application/knowledge.py` | Application | Phase A 保持旧 Document 状态和共享 Chunk | 录入后兼容切块路径 | Slice 6 独立 Contract |
| `backend/app/infrastructure/container.py` | Bootstrap | 渐进装配，避免一次性移动全仓库 | 同时构造旧插件与新 Pipeline 适配器 | Slice 6 |

新增例外必须追加到本表。未登记的依赖违规不得通过架构检查。
| `backend/app/plugins/builtin.py` | Plugins | 旧租赁领域答案逻辑尚未迁移 | 导入 `infrastructure.rental`，Import Linter 定点例外 | Slice 6 |
| `backend/app/plugins/legal_lease_risk/pack.py` | Plugins | 法律包复用旧解析工具 | 导入 `infrastructure.parsing`，Import Linter 定点例外 | Slice 6 |
