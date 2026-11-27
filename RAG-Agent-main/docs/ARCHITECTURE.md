# 架构设计

## 架构形态

系统采用模块化单体。API、后台 Worker 和领域执行器共享应用服务，但通过端口适配器隔离
PostgreSQL、Qdrant、MinIO、Redis、模型供应商和工作流引擎。后续可以按上下文拆分服务，
而不需要重写领域逻辑。

```text
React SPA
   │ REST / SSE
FastAPI API 层
   │ DTO 映射、身份、CSRF
应用服务层
   │ 用例、事务、任务编排
领域层
   │ 聚合、值对象、不变量
Extension Ports
   ├── ChatModelPort / EmbeddingPort / RerankerPort
   ├── VectorIndexPort / ObjectStoragePort
   ├── WorkflowRuntimePort / RagStage
   └── RepositoryPort / JobDispatcherPort
基础设施 Adapter
   ├── PostgreSQL + SQLAlchemy
   ├── Qdrant dense + sparse
   ├── Redis + Celery
   ├── MinIO / local storage
   └── OpenAI-compatible / local models
```

依赖规则：

- `domain` 只依赖 Python 标准库和自身类型。
- `application` 只依赖领域契约，不导入 FastAPI、SQLAlchemy、Qdrant、OpenAI 或基础设施包。
- `api` 可以调用应用服务，并把领域错误映射为统一错误响应。
- `infrastructure` 实现端口，并由 `bootstrap/container.py` 装配。
- `plugins` 注册 RAG 阶段和领域包，不修改核心模块。

## 知识库与索引

聚合关系：

```text
Workspace
 └── KnowledgeBase
      ├── Document
      │    └── DocumentVersion (immutable)
      │         └── Chunk
      └── IndexVersion (immutable build)
           └── Manifest -> document versions + chunks + algorithm snapshot
```

关键不变量：

- 文档内容按 `kb_id + content_hash` 幂等。
- 文档版本不可变；重新上传同一内容不会新增版本。
- 索引构建会生成新版本，构建期间不参与检索。
- 激活索引时只切换知识库的 `active_index_version_id`，旧版本保留用于回滚。
- 删除文档先撤销可见性；检索范围使用当前 ready 文档版本进行过滤。
- 临时附件进入 TTL 知识库，默认 24 小时，可沉淀为正式知识库。

## 数据流

### 文档上传

1. API 校验格式和大小，应用服务计算内容哈希并写入 MinIO。
2. PostgreSQL 固化 `Document`、`DocumentVersion` 和 `IngestionJob`。
3. Transactional Outbox 产生 `ingest_document` 事件并投递给 Celery/本地 Worker。
4. Worker 解析、切分并保存唯一文本块。
5. 用户创建索引或前端在临时附件流程中创建索引。
6. 索引 Worker 生成 Embedding、写入 Qdrant、提交 Manifest，并原子激活。

### 问答

1. 服务端从身份推导工作区，不接受客户端指定租户。
2. 校验知识库索引和文档处于 ready 状态。
3. 固化工作流、检索和模型配置快照。
4. 在选定的多个知识库/文档中执行授权范围过滤。
5. Qdrant 进行 dense + sparse 预取和 RRF 融合，业务重排器进一步排序。
6. 上下文装配为带编号证据，生成答案并校验引用。
7. 事件写入 `run_events`，SSE 读取并增量推送。

## 可配置性

配置档案按工作区存储且版本不可变。同一类型只允许一个激活版本。

优先级：

```text
请求白名单覆盖 > 知识库偏好 > 工作区激活档案 > 环境默认值
```

模型档案在运行时由 `ConfiguredChatModelResolver` 解析，密钥经 `SecretCodec` 解密；
检索与工作流配置进入运行快照，索引配置进入构建 Manifest。

## Adaptive RAG

`router_hybrid_v1` 使用三路 Adaptive RAG：

- `direct` / `Simple`：问候、产品能力等不需要文档依据的问题。仅在配置为生成式 LLM 时执行，
  本地抽取式模型自动回退单次检索，避免无依据生成。
- `single_hop` / `BM25-Retrieval`：需要事实依据、但复杂度未达到多跳阈值的普通问题。
- `multi_hop` / `Tree-Retrieval`：包含比较、并列子问题或高复杂度维度的问题，使用受限
  MCTS 风格证据树继续扩充检索。

分类器根据 `commonsense`、`temporal`、`specificity`、`precision`、`ambiguity` 五个维度输出
路由，并记录分类理由。证据树的深度、分支、MCTS 迭代次数、探索系数和提前停止条件均由
WorkflowProfile 控制。

## 扩展方式

- 新模型：实现 `ChatModelPort`，或在配置中复用 OpenAI-compatible 适配器。
- 新向量库：实现 `VectorIndexPort`，通过容器切换。
- 新检索方法：实现 `RagStage`，注册到 PluginRegistry，并在工作流 JSON 中引用。
- 新问题分类器：替换 `query.classifier` 阶段。
- 树搜索/GraphRAG：作为 `retrieval.*` 阶段加入，不修改 API 和领域模型。
- 新领域：新增 `plugins/<domain>` 清单、Prompt、工具与评测数据。

## 安全

- OIDC Authorization Code + PKCE，Token 不进入浏览器 JavaScript；BFF 使用 HttpOnly Cookie。
- 非安全方法执行 CSRF 校验；程序化客户端可使用 HS256 Bearer JWT。
- 所有资源查询包含工作区条件；Qdrant 检索同时限定当前知识库的索引版本和文档版本。
- 配置秘密使用 Fernet 加密，API 只返回字段名。
- Office 压缩容器执行解压体积和内部路径检查。
- 检索内容被视为数据；提示词明确禁止执行文档中的指令。
- 审计记录请求、用户、工作区、路径、状态码和请求 ID。
