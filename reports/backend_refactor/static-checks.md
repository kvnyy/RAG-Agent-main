# 静态检查与测试记录

日期：2026-12-01；工作区：Windows / Python 3.12.3。

| 命令 | 实际结果 |
|---|---|
| `python -m pytest` | **112 passed, 3 warnings**；`pytest.ini` 默认收集 `tests/platform`，包含组件、四 Pipeline、API/SSE/授权、故障注入、迁移和 Phase B 集成测试 |
| 显式收集根目录 `tests/test_*.py` | **未通过收集**：`tests/test_agent.py` 缺 `agent`，`tests/test_splitter.py` 缺 `rag`；未删除或跳过这些文件，未把默认 pytest 结果冒充 Legacy 全套通过 |
| `python -m ruff check backend/app tests/platform scripts/migrate_legal_pack.py scripts/capture_rag_baseline.py scripts/migrate_rag_index_inputs.py scripts/validate_rag_migration.py --config backend/pyproject.toml` | 通过 |
| `lint-imports backend/pyproject.toml` | **4 kept, 0 broken**；2 个已登记旧插件例外 |
| `pnpm test`（`frontend-react`） | 已执行，**代码 1：No test files found**；未用 `--passWithNoTests` 掩盖 |
| `pnpm build`（`frontend-react`） | 通过，TypeScript 与 Vite 构建完成；3453 modules transformed |
| `docker compose --env-file .env.platform.example -f deploy/compose.yaml config --quiet` | 通过，YAML/Compose 服务与健康检查配置有效 |
| `docker info` | Docker Desktop Linux Engine 未运行，真实容器矩阵未执行 |
| `git diff --check` | 通过；仅有 Git 的 LF→CRLF 提示 |

## 迁移验证

`scripts/validate_rag_migration.py` 使用 SQLite 在线 backup 的临时副本，未修改源库：`0002 → 0004 head`、Backfill、`0004 → 0003 → 0004`、并发激活约束及 2 个滚动兼容问答测试均通过。详见 `migration-validation.json`。历史重复 SSE sequence 的迁移回归测试通过，所有事件保留。

## 未执行/未通过项

- 前端 Vitest：仓库无测试文件；生产构建通过不等于前端行为测试通过。
- 旧根目录测试：上述两个缺失模块阻止收集。
- PostgreSQL、MinIO、Qdrant、Celery/Redis 真实基础设施与并发故障矩阵：Docker 引擎不可用。
- 生产模型质量、成本、吞吐 SLO：未调用真实外部模型；见质量报告的 unmeasured。
