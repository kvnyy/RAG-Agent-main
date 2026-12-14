# 代码仓库接手问答平台（RAG-Agent）

面向公开 GitHub Python 仓库的**项目接手与代码理解问答系统**：固定仓库的一个提交版本，
把源码、原有项目文档与 OpenWiki 生成 Wiki 构建为带版本和行号定位的可溯源知识库，
通过自然语言回答项目结构、符号位置、调用链、构建运行等问题，答案绑定文件路径与行号
或文档章节，证据不足时拒答。

平台内核保持领域中立（FastAPI + DDD 分层 + 插件化工作流），唯一内置业务域是
`backend/app/plugins/code_repo/`。自适应检索（`adaptive_rag/`）作为通用路由能力保留，
树搜索为可选对照，不依赖任何特定业务语料。

## 架构

```
React 前端 (frontend-react)
        │  REST / 兼容接口
        ▼
FastAPI（backend/app/api）
        │
应用层 application/  ── 领域层 domain/（RagState、Evidence、RagStage 协议，中立）
        │
基础设施 infrastructure/（容器装配、SQLAlchemy、BM25、本地向量、对象存储、Celery）
        │
rag/ 通用 RAG 组件（解析、索引、检索、重排、上下文装配、生成、引用校验）
adaptive_rag/ 自适应三路由（直接回答 / 单步检索 / 多步检索）
plugins/
  └─ code_repo/  代码仓库接手问答域（本课题主线）
```

`code_repo` 域内部对应课题的三个支撑模块：

| 模块 | 位置 | 职责 |
|---|---|---|
| 结构感知路由 | `plugins/code_repo/router.py` | direct / single_hop / multi_hop 三路径 |
| 证据去噪融合 | `plugins/code_repo/evidence_fusion.py` | 不相关 / 重复一致 / 近名异实体 / 版本冲突四分类 |
| IRCoT 多步检索 | `plugins/code_repo/ircot.py` | 代码实体线索、访问去重、无参考答案停止准则 |
| 可溯源证据单元 | `plugins/code_repo/evidence.py` | e=(text, source_type, scope, version, locator, status) |
| OpenWiki 接入 | `plugins/code_repo/openwiki/` | 读 `.claims`/`.page-manifest`，缺失自动退两源 |

## 目录

```
backend/app/
  api/            FastAPI 路由（routes + legacy 兼容）
  application/    应用服务与端口
  domain/         领域模型与协议（不依赖框架与基础设施）
  infrastructure/ 容器、数据库、BM25、向量、存储、Celery
  rag/            通用 RAG 组件
  adaptive_rag/   自适应路由
  plugins/code_repo/   代码仓库域
  migrations/     Alembic 迁移（单条 baseline）
experiments/code_repo/  离线 pilot 与评测（不随服务启动）
tests/platform/   平台与 code_repo 契约测试
frontend-react/   React 界面
deploy/           Compose 配置
```

## 快速开始

```bash
python -m venv .venv && source .venv/bin/activate   # Windows: .venv\Scripts\activate
pip install -r backend/requirements.txt
# 本机 CPU 检索另需：pip install rank-bm25 sentence-transformers faiss-cpu

# 数据库迁移（单条 baseline，默认 sqlite 到 data/platform.db）
python -m alembic -c backend/alembic.ini upgrade head

# 启动后端
python -m uvicorn backend.app.main:app --reload --port 8000
# 接口文档 http://127.0.0.1:8000/docs
```

聊天模型走 OpenAI 兼容接口（含国内 coding 套餐），从环境变量读取密钥；
未配置时使用确定性的 `ExtractiveChatModel` 离线兜底，便于无 key 开发与测试。

## 离线 pilot（第一阶段）

```bash
cp experiments/code_repo/configs/pilot_requests.example.yaml \
   experiments/code_repo/configs/pilot.yaml   # 填仓库路径、冻结提交、模型快照
export CODE_REPO_API_KEY=...                  # 不设则自动 dry-run
python -m experiments.code_repo.run_pilot \
  --config experiments/code_repo/configs/pilot.yaml
```

pilot 对每题跑「直接生成」与「普通 BM25 RAG」两条件，把答案、引用定位、
输入/输出 token、检索轮数与延迟逐题落 JSONL，用于取得失败模式基线。
pilot 题目不进入正式测试集。

## 测试与质量

```bash
python -m pytest                                  # 全量契约测试
python -m ruff check backend/app tests --config backend/pyproject.toml
lint-imports backend/pyproject.toml              # 分层依赖边界
```

## 边界

当前定位为公开 GitHub Python 仓库的项目接手问答，不做测试执行、测试用例生成、
缺陷修复、维护决策、多语言与私有仓库权限体系。企业项目仅在取得授权后作为可选扩展，
与公开仓库实验分开统计。
