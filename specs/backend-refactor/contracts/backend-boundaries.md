# 后端与 RAG 模块依赖契约

## 1. 目标依赖方向

```text
api / worker / legacy
          |
          v
     application  ----------------> domain
          |                            ^
          v                            |
   rag/workflows -> rag pipelines -> rag/contracts
          ^                            ^
          |                            |
 adaptive_rag / plugins                |
                                        |
infrastructure -> application ports + rag/contracts + domain
bootstrap/container -> 所有具体装配
```

允许 `application` 使用 `rag` 的 Pipeline/Workflow；禁止 `rag` 反向依赖 `application`。`domain` 保持最内层纯业务模型，RAG 运行时 DTO 放在 `rag/contracts`，不塞回领域实体。

## 2. 模块职责

| 模块 | 拥有 | 禁止 |
|---|---|---|
| `api/` | HTTP/SSE、DTO、认证上下文、CSRF、错误映射 | Repository、Parser、LLM、VectorStore、Pipeline 内部细节 |
| `application/` | 用例、授权协调、UoW、任务、查询服务、配置快照、应用端口 | FastAPI、ORM Session、具体模型/存储 SDK |
| `domain/` | 聚合、值对象、不变量、领域错误 | RAG Pipeline、HTTP、DB、Queue、模型 SDK |
| `rag/contracts/` | Pipeline 数据类型、组件端口、模型/检索存储端口、组件描述 | 对其他应用层的导入、网络/文件/数据库副作用 |
| `rag/ingestion/` | Reader/Parser/Metadata/Normalizer 编排 | API、ORM、模型生成答案 |
| `rag/indexing/` | Chunker、Enricher、IndexWriter、Manifest 编排 | 激活索引、HTTP 鉴权、旧索引覆盖 |
| `rag/retrieval/` | PreProcessor、Retriever、PostProcessor 编排 | 最终答案生成、具体 Qdrant/ES 客户端 |
| `rag/generation/` | Context/Prompt/Generator/Parser/Citation | 具体 OpenAI SDK、检索存储查询 |
| `rag/workflows/` | Standard/Adaptive 编排接口与 Standard 实现 | 基础设施装配、业务事务 |
| `adaptive_rag/` | 五维分类、路由、Tree/MCTS 等算法 | API、Container、具体模型内部属性 |
| `plugins/` | 端口实现、业务领域包、组件元数据 | 修改核心 Pipeline、隐式全局单例 |
| `infrastructure/` | 模型/存储/ORM/任务/遥测适配器 | 用例编排、领域规则复制 |
| `bootstrap/` | Settings、ComponentRegistry、Container、生命周期 | 请求处理与算法实现 |

## 3. 端口归属

- `application/ports/`：UnitOfWork、业务 Repository、JobDispatcher、Authorization、SecretCodec 等通用应用端口。
- `rag/contracts/models.py`：ChatModel、Embedding、Reranker。
- `rag/contracts/stores.py`：DocumentReadStore、LexicalIndex、VectorIndex 等 RAG 专用端口；通用 ObjectStore 可由 application 端口提供。
- `rag/contracts/`：Reader、Parser、MetadataExtractor、Chunker、PreProcessor、Retriever、PostProcessor、Generator。

## 4. 注册与装配

- ComponentRegistry 以 `kind + name` 为键，记录 `contract_version` 和 `config_schema`。
- 只有 Container/PipelineBuilder 可查询注册表；组件不得自行从全局注册表获取其他组件。
- PipelineBuilder 将已解析配置和显式依赖注入组件，运行期不读取环境变量。
- 旧 PluginRegistry/RagStage 通过适配器兼容，新的细粒度组件不强迫实现通用 RagStage。

## 5. 自动检查

1. `domain` 不导入任何其他应用包或第三方框架。
2. `rag` 不导入 `api`、`application`、`infrastructure`、`bootstrap`、`adaptive_rag`、`plugins` 或外部 SDK。
3. `application` 不导入 `api`、`infrastructure`、具体插件/模型客户端。
4. `adaptive_rag`、`plugins` 不导入 API、Container 或具体基础设施。
5. 业务路由不得出现 `container.repository`。
6. Generator/Adaptive 不得访问具体模型 `.client`、`.model` 等内部属性。

迁移期例外必须登记文件、所有者、建立原因和移除切片。
