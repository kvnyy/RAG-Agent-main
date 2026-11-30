# 通用可配置 RAG 文档问答平台

这是项目的 v3 平台实现。旧版 Streamlit + 单体 Agent 代码仍保留在 `frontend/` 和
`backend/src/`，用于兼容 `/chat`、`/ask` 等旧接口；新系统位于 `backend/app` 与
`frontend-react`。

## 能力

- React 企业端：多知识库/多文档问答、临时附件、流式回答、引用侧栏、运行轨迹与反馈。
- 知识库：文档解析、内容哈希幂等、临时附件 TTL、不可变索引版本、激活与回滚。
- 配置中心：模型、索引、检索、工作流、Prompt 与领域包档案的版本化和激活。
- 可扩展 RAG：查询改写、问题分类、稠密+稀疏检索、RRF、重排、引用校验。
- 高级检索示例：`router_hybrid_v1` 工作流，受深度、分支和调用次数约束的多跳证据检索。
- AdaptiveRAG：按 Simple、BM25-Retrieval（兼容标签，实际为纯稠密单跳）、Tree-Retrieval 自动选择直接回答、多查询稠密检索或
  MCTS 风格证据树检索。
- DDD 分层：API、应用服务、领域、基础设施，以及通过 entry point 注册的插件。
- 企业治理：OIDC BFF、CSRF、角色鉴权、工作区隔离、配置密钥加密、审计和 Trace。
- 标准容器栈：PostgreSQL、Qdrant、Redis/Celery、MinIO、Nginx。

## 本地开发

Python 3.11 是生产镜像目标版本。本地默认使用 SQLite、内存向量索引和抽取式回答，
无需先启动外部服务。

```powershell
python -m pip install -r backend\requirements-dev.txt
python -m alembic -c backend\alembic.ini upgrade head
python -m uvicorn backend.app.main:app --reload --port 8000
```

另开终端：

```powershell
cd frontend-react
corepack enable
pnpm install
pnpm dev
```

访问 `http://127.0.0.1:5173`。默认 `AUTH_MODE=dev`，仅用于本地开发。

配置真实模型：

```powershell
$env:CHAT_BACKEND="openai_compatible"
$env:CHAT_BASE_URL="https://api.deepseek.com"
$env:CHAT_MODEL="deepseek-chat"
$env:CHAT_API_KEY="..."
```

也可以安装 `backend/requirements-ml.txt` 后使用中文 Embedding、CrossEncoder 和 OCR。

## Docker Compose

```powershell
Copy-Item .env.platform.example .env
docker compose --env-file .env -f deploy\compose.yaml up --build
```

访问：

- 前端：`http://localhost:8080`
- API：`http://localhost:8000/api/v1`
- OpenAPI：`http://localhost:8000/docs`
- MinIO 控制台：`http://localhost:9001`

生产部署必须配置独立的 `SESSION_SECRET`、`CONFIG_ENCRYPTION_KEY`、MinIO 密码和 OIDC。

## 测试

```powershell
python -m pytest
python -m ruff check backend\app tests\platform scripts\migrate_legal_pack.py --config backend\pyproject.toml
lint-imports backend\pyproject.toml
cd frontend-react
pnpm build
```

## 旧数据迁移

`legal_lease_risk` 已经是独立领域包。将旧规程、模板和回归样本迁移进新知识库：

```powershell
$env:JOB_BACKEND="inline"
python scripts\migrate_legal_pack.py
```

脚本从原始文档重建索引，不迁移旧 Chroma 数据。旧 `/chat` 与 `/ask` 仍作为兼容门面开放一个版本。

## 租房合同避坑演示

后端运行时执行：

```powershell
python scripts\seed_legal_demo.py
```

脚本会创建或复用“租房合同”知识库，导入法规、官方模板和风险样本，激活
`lease_contract_guard_v1` 索引/检索/Prompt/领域包/工作流，并构建新索引。

可以在问答页直接尝试：

- 合同约定押金为三个月租金且押金不予退还，有哪些风险、依据和修改建议？
- 二房东转租合同需要核验哪些材料？
- 甲醛房、维修责任转嫁和单方涨租条款分别有什么风险？

更多设计：

- [架构设计](docs/ARCHITECTURE.md)
- [API 与 SSE](docs/API.md)
- [扩展开发](docs/EXTENSION_GUIDE.md)
