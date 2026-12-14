# API 与事件协议

API 前缀为 `/api/v1`，错误响应统一为：

```json
{
  "code": "conflict",
  "message": "知识库尚未建立可用索引",
  "details": {},
  "request_id": "..."
}
```

浏览器使用 `rag_session` HttpOnly Cookie。OIDC 模式下，非 GET 请求需带
`X-CSRF-Token`；该值由 `GET /api/v1/auth/session` 返回。程序化客户端可发送
`Authorization: Bearer <JWT>`。

## 核心资源

| 方法 | 路径 | 说明 |
|---|---|---|
| GET | `/auth/session` | 当前身份、角色、工作区和 CSRF Token |
| GET | `/capabilities` | 注册插件与运行时能力 |
| POST | `/knowledge-bases` | 创建知识库 |
| GET | `/knowledge-bases` | 列出知识库 |
| POST | `/knowledge-bases/{id}/documents` | 多文件上传，返回 202 |
| GET | `/knowledge-bases/{id}/documents` | 查询文档状态 |
| DELETE | `/knowledge-bases/{id}/documents/{doc_id}` | 撤销文档 |
| GET | `/ingestion-jobs/{id}` | 查询解析任务 |
| GET | `/ingestion-jobs/{id}/events` | SSE 解析进度 |
| POST | `/knowledge-bases/{id}/index-builds` | 创建不可变索引版本 |
| GET | `/knowledge-bases/{id}/index-versions` | 索引版本历史 |
| POST | `/knowledge-bases/{id}/index-versions/{vid}/activate` | 激活或回滚 |
| POST | `/temporary-attachments` | 上传临时附件并创建临时知识库 |
| POST | `/temporary-attachments/promote` | 沉淀为正式知识库 |
| POST | `/config-profiles` | 发布配置版本 |
| GET | `/config-profiles` | 查询配置档案 |
| POST | `/config-profiles/{id}/activate` | 激活配置 |
| POST | `/config-profiles/{id}/validate` | 校验配置 |
| POST | `/chat/runs` | 创建问答运行，返回 202 |
| GET | `/chat/runs/{id}` | 查询最终回答和引用 |
| GET | `/chat/runs/{id}/events` | SSE 运行事件 |
| POST | `/feedback` | 提交答案/引用反馈 |

## SSE

所有流都支持 `Last-Event-ID`。事件包括：

- `run.started`
- `stage.started`
- `stage.progress`
- `stage.completed`
- `retrieval.completed`
- `answer.delta`
- `citation`
- `run.completed`
- `error`
- `stream.end`

前端使用带 Cookie 的 `fetch` 读取流，而不是 `EventSource`，以便支持企业身份和断线续传。

## 旧接口

以下接口保留一个版本：

- `POST /chat`
- `POST /ask`
- `POST /ask/stream`
- `POST /upload`
- `GET /documents`
- `DELETE /documents/{filename}`
- `POST /feedback`
- `GET /health`
- `GET /status`

`/chat` 与 `/ask` 统一走平台 RAG 问答工作流，响应保持旧 JSON 结构；
代码仓库接手问答由 `code_repo` 领域包承载。
