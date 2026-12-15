# 后端配置

代码项目功能的配置与验收见 [项目快速开始](../specs/code-repo-projects/quickstart.md)。

| 项目变量 | 默认值 | 约束与用途 |
|---|---|---|
| REPOSITORY_LOCAL_ENABLED | false | 仅 development/dev/test 且 AUTH_MODE=dev/disabled 时允许本地来源 |
| REPOSITORY_LOCAL_ROOTS | 空 | 允许的绝对根目录；Windows 用分号分隔，Linux 用冒号；最终真实路径必须在根目录内 |
| REPOSITORY_WORK_DIR | data/repository_projects | 托管快照及生成副本；API/worker 必须共享同一绝对路径和持久化卷 |
| REPOSITORY_MAX_BYTES | 67108864 | Git 归档及分析内容大小上限，含归档开销；不是 clone 对象库磁盘配额 |
| REPOSITORY_MAX_FILE_BYTES | 2097152 | 单文件内容上限，超限文件记录覆盖缺口 |
| REPOSITORY_MAX_FILES | 10000 | 导出的文件数量上限 |
| OPENWIKI_VERSION | 空；模板为 0.9.0 | 当前只审核并接受 0.9.0，安装版本必须一致；不自动升级 |
| OPENWIKI_COMMAND | openwiki | 用于定位本机 npm 包，不通过 shell 执行 shim |
| OPENWIKI_PACKAGE_DIR | 空 | 本机无法自动定位时填含 package.json 的包目录；镜像为 /opt/openwiki/node_modules/openwiki |
| OPENWIKI_MODEL | 空 | 空时使用 CHAT_MODEL；生成器使用环境 CHAT_API_KEY、CHAT_BASE_URL，不读取 UI 中的模型 Profile Secret |
| OPENWIKI_TIMEOUT_SECONDS | 1800 | 每次外部 CLI 的最长运行秒数；超时结束进程树 |

本机运行需要 Git、Node.js >=22.22 和 `npm install -g openwiki@0.9.0`。
OpenWiki 接受显式选择的兼容 API provider；配置指纹不含密钥，临时 provider 配置会清理。
未配置生成器时构建明确失败，不以模板文档冒充生成成功。源码、README/配置、生成 Claim 共用固定提交。
仅支持提交对象；忽略未提交修改和未跟踪文件，不递归子模块、不下载 LFS，不执行目标代码。
真实 .env*、.pem、.key 不进入分析；.env.example/sample/template 可保留。

Compose 镜像包含固定 OpenWiki 与 Node/Git，API 与 worker 共享 `repository-projects` 卷；
多主机部署需换成两端可访问、路径一致的存储。旧构建与失败副本目前保留，需运营侧设置磁盘配额与保留策略。
项目关键词检索从 SQL 的固定索引范围读取，避免多 worker 的本地 BM25 文件不同步；
其扫描开销随构建切片数量增长，当前依靠仓库体积/文件数限制控制规模。
升级执行 `python -m alembic -c backend/alembic.ini upgrade head`；
回滚至 `20261214_0001` 仅删除五张项目表，既有平台数据保留，但项目历史不可恢复，回滚前应备份。

配置入口是 `backend/app/bootstrap/settings.py`；`.env.platform.example` 是可复制模板，不包含真实凭据。Profile 快照控制单次 RAG 运行，环境变量控制部署默认值。

| 变量 | 默认值/示例 | 用途 |
|---|---|---|
| APP_ENV | development；生产 production | 生产模式禁止静默模型降级 |
| DATABASE_URL | sqlite:///data/platform.db | SQLAlchemy 数据库 URL |
| STORAGE_BACKEND / LOCAL_STORAGE_DIR | local / data/object_store | Object Storage 后端及本地目录 |
| MINIO_ENDPOINT / BUCKET | localhost:9000 / rag-files | MinIO 地址和桶 |
| MINIO_ACCESS_KEY / MINIO_SECRET_KEY | 无安全默认值 | MinIO 凭据，生产由 Secret 管理器注入 |
| VECTOR_BACKEND / MEMORY_VECTOR_PATH | memory / data/memory_vectors.json | Memory 或 Qdrant；本地持久化路径 |
| QDRANT_URL / COLLECTION / API_KEY | localhost:6333 / rag_chunks / 空 | Qdrant 连接和凭据 |
| EMBEDDING_BACKEND / MODEL / DIMENSIONS | hash / 空 / 384 | hash、sentence_transformers、openai_compatible；维度变更必须重建索引 |
| EMBEDDING_BASE_URL / API_KEY | 空 | OpenAI-compatible Embedding；密钥不入库明文 |
| CHAT_BACKEND / BASE_URL / MODEL | extractive / DeepSeek URL / deepseek-chat | 默认 ChatModel；生产初始化失败直接报错 |
| CHAT_API_KEY | 空 | 默认模型密钥；DEEPSEEK_API_KEY 仅兼容别名 |
| RERANKER_BACKEND | lexical | 默认词法重排 |
| ADAPTIVE_RAG_RERANKER_MODEL / DEVICE | 空 / cpu | 空时显式使用开发 lexical fallback；生产质量需配置 CrossEncoder |
| JOB_BACKEND / REDIS_URL | thread / redis://localhost:6379/0 | thread、inline、celery；生产推荐 celery |
| AUTH_MODE | 模板为 oidc | `dev` 只允许本地；生产使用 oidc |
| SESSION_SECRET / CONFIG_ENCRYPTION_KEY / AUTH_JWT_SECRET | 模板均为待替换值 | 会话、Profile Secret 加密、JWT；使用独立高熵 Secret |
| OIDC_ISSUER / CLIENT_ID / CLIENT_SECRET / REDIRECT_URI | 空 | OIDC 提供方配置 |
| OIDC_DEFAULT_WORKSPACE_ID / ROLE | workspace-default / viewer | 首次登录映射，最小权限 |
| DEV_WORKSPACE_ID / NAME | workspace-default / 默认工作区 | 仅开发身份 |
| FRONTEND_URL / CORS_ORIGINS | localhost | 回调与逗号分隔允许来源，不使用不受控通配符 |
| MAX_UPLOAD_BYTES / TEMP_KB_TTL_HOURS | 209715200 / 24 | 上传上限与临时知识库 TTL |
| BM25_PERSIST_PATH | data/domain_bm25.json | BM25 持久化文件 |

## Profile 开关与降级

- `index_ownership_enabled` 默认 false；只有按迁移 Runbook 排空旧 Worker 后才为新 Profile 开启 Phase B。
- `allow_multiple_configurations=true` 必须搭配索引直属 Chunk，禁止在共享 Chunk 上混用切块配置。
- Ingestion 的 `allow_fallback=true` 才允许 MetadataExtractor 降级，并写入 Trace；空解析和不可恢复 Parser 错误仍失败。
- `fast/normal/ultra/deep` 是不可变 Workflow 预设，通过 `profile_overrides.preset` 选择；覆盖值不会改变全局预设。

生产 Secret 由部署平台注入环境变量；可持久化模型 Secret 由 ConfigService 使用 `CONFIG_ENCRYPTION_KEY` 加密。不要提交 `.env`、数据库/WAL、模型密钥或将 Secret 写入 Trace。
