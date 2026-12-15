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
# 固定版本代码项目接口

项目接口沿用 `/api/v1` 身份、CSRF 与工作区隔离。读取需 viewer，创建和构建需 editor。
本地来源路径仅作为创建输入，不出现在项目输出。完整请求契约见
[projects.md](../specs/code-repo-projects/contracts/projects.md)。

| 方法与路径（省略 /api/v1） | 行为 |
|---|---|
| POST /projects | name、source_type=github/local、source_locator；返回 201 |
| GET /projects、/projects/{id} | 工作区项目及当前已发布构建 |
| POST /projects/{id}/builds | ref=HEAD、language=zh/en；返回 202，持久化后异步派发 |
| GET /projects/{id}/builds、/project-builds/{id} | 版本历史及阶段、错误、覆盖与来源核验报告 |
| GET /project-builds/{id}/events | SSE，支持 Last-Event-ID，事件序号可恢复 |
| GET /project-builds/{id}/docs、/docs/{page_id} | 页面列表及 Markdown、Claim 和所有源码依据 |
| GET /project-builds/{id}/source?path=... | 哈希校验后的固定提交 UTF-8 源码；拒绝越界路径 |
| POST /projects/{id}/chat/runs | question、build_id/session_id、mode=single/adaptive；返回 202 ChatRun |
| GET /projects/{id}/chat/runs/{run_id}/sources | 当前用户运行的引用来源；构建、提交、文件/行范围或 Wiki 原始依据 |

问答复用 `/chat/runs/{run_id}` 与 `/events`。项目事件包括 `project.query_plan`、
`project.retrieval`、`project.assessment`、`project.stopped`，仅提供证据需求、缺口和预算摘要。
自适应最多 3 轮、6 个去重查询、6 次模型调用（包含最终回答），90 秒为补查边界检查；
在途调用仍受模型适配器超时限制。single 只检索一次并回答一次。
无语义能力或非法规划时显式退回单轮；非法评估、重复查询、无增益、预算耗尽停止补查。
会话绑定首次选择的成功构建，切换版本需新建会话；已发布构建的索引 ID 固定，不追随 KB 当前活动指针。

失败构建不会替换旧成功版本。页面“按此提交重试”创建新构建；未被队列接收的 Outbox 事件可重放，
任务重放复用已落库快照/文档阶段，并以 fencing 阻止过期 worker 发布。配置改变时应创建新构建。
