# 代码仓库文档与自适应问答：目标架构及实施方案

状态：设计方案，尚未实现。基于 2026-12-14 的需求澄清和代码检查。

## 1. 产品目标与已确认边界

第一验收目标是：输入仓库，生成可信、覆盖维护者接手需求的项目文档。
问答在同一仓库版本上使用源码、原有文档和生成文档，并根据证据缺口动态补查。

已确认范围：

- 输入支持公开 GitHub 仓库，以及后端所在机器可读取的本地 Git 仓库。
- 第一版深度支持 Python，结合 Markdown、依赖清单和配置文件；其他语言展示覆盖缺口。
- 仅分析已提交内容。GitHub 默认分支或本地 HEAD 必须先解析为确定的 commit SHA。
- 仅静态分析，不安装目标项目依赖、不 import 目标模块、不执行其代码或测试。
- 读者是接手维护项目的开发者，重点是模块职责、核心流程和修改入口。
- 自适应由问题语义和检索后的证据缺口共同驱动，包含动态补查及明确的停止原因。

本文建议以 OpenWiki 为第一版文档生成引擎。用户已提出优先复用它的质量优势；
尚未进行同模型、同仓库的生成质量对比，因此不把“优于自建”当成已验证结论。

实施默认值：本地导入仅在本机部署模式开放；更新由用户手动触发，第一版不接 webhook；
每次问答只绑定一个项目的一个构建版本；首版从全量构建开始，增量复用后置。

## 2. 用维护任务定义文档质量

| 任务 | 文档应回答的问题 | 可核查结果 |
|---|---|---|
| 找到入口 | 从哪里启动，配置和组件在哪里装配？ | 入口、配置优先级、装配位置及源码定位 |
| 追踪流程 | 核心功能从输入到输出经过什么？ | API/入口、模块、数据存储、关键分支及异常处理 |
| 定位修改范围 | 新增一种能力要改哪里，参考哪些测试？ | 扩展接口、实现与注册位置、配置及相关测试 |

以本仓库 Python 后端为初始例子：后端启动和模型装配、上传文档到检索证据的流程、
新增检索方法的修改位置。换仓库时，核心流程与扩展任务需要按实际代码调整。

第一版文档目录建议：项目概览、启动与配置、模块与依赖、核心流程、数据与状态、
扩展与修改指南、测试导航、分析覆盖及未确认事项。无对应能力的章节明确标注不适用。

“完整”指约定任务与范围的覆盖，而非解释所有函数。每章必须有来源，或明确说明证据缺口。
安装和测试命令标注为项目声明，未经执行验证。静态调用推断不能写成运行时已验证关系。

## 3. 总体架构：模块化单体，两条业务流程

保留 FastAPI、React、后台 Worker、现有存储和检索管线。业务划分为仓库接入、
证据构建、文档生产、自适应问答、项目管理五项职责，不拆成五个微服务。

```mermaid
flowchart TD
    URL[公开 GitHub URL] --> SNAP[固定提交的仓库快照]
    LOCAL[本地 Git 路径] --> SNAP
    SNAP --> PARSE[Python / 原有文档 / 配置解析]
    SNAP --> WIKI[OpenWiki 文档生成]
    WIKI --> CHECK[版本、引用和覆盖检查]
    CHECK --> DOCS[版本化文档与阅读页面]
    PARSE --> EVIDENCE[统一证据表示]
    CHECK --> EVIDENCE
    EVIDENCE --> INDEX[现有索引与检索管线]
    INDEX --> QA[问题分析 / 检索 / 缺口检查 / 补查 / 回答]
```

文档生产与问答分别编排。文档生产调用 OpenWiki；问答使用自身的检索与生成接口。
第一版不要求 OpenWiki 使用本系统的 AST 结果，它可独立读取同一快照。
生成完成后统一导入文档与 Claims，避免为了统一接口而重写 OpenWiki 的调研过程。

## 4. 依赖方向与代码位置

保留当前 import-linter 约束：domain 不依赖框架；application 通过端口调用外部能力；
rag 不依赖业务插件；plugins 不导入基础设施或装配代码。具体装配沿用实际存在的
`backend/app/infrastructure/container.py`，暂不为目录命名进行搬迁。

以下为建议新增或扩展位置，不表示这些文件已经实现：

```text
backend/app/
  api/project_routes.py                 # 项目、构建、文档、源码读取和项目问答入口
  application/projects.py               # 项目管理、导入请求、问答范围绑定
  application/project_builds.py         # 快照、生成、校验、索引、发布编排
  application/ports/repository_content.py
                                        # 获取快照、分析内容、生成文档的接口
  domain/project_models.py              # 项目、快照、构建和生成产物的纯数据模型
  domain/project_store.py               # 项目存储接口，避免扩大现有大 RepositoryPort
  infrastructure/repository_sources.py  # GitHub / 本地 Git 适配
  infrastructure/openwiki_generator.py # 受控子进程调用、结果和错误转换
  infrastructure/project_store.py       # 数据库持久化
  plugins/code_repo/
    parsers/                            # Python、文档、配置的结构与定位提取
    openwiki/adapter.py                 # 读取页面与 Claims，检查来源版本
    evidence.py                         # 代码领域证据与定位
    router.py                           # 语义查询计划与规则约束
    evidence_fusion.py                  # 去重、实体区分与冲突处理
    ircot.py                            # 证据缺口驱动的迭代控制
    workflow.py                         # code_repo_v1，组合现有检索与生成能力
  rag/                                  # 继续提供通用索引、检索、上下文和生成管线
```

应用服务不直接调用 `CodeRepoPack` 或 `subprocess`，通过注入的分析端口和生成端口编排。
基础设施实现分析端口时可调用 code_repo 插件。插件内的问答工作流在容器中注册；
不要从 `rag/workflows/` 反向导入插件。

前端增加项目列表、项目构建进度及项目详情页。详情包含文档、源码、问答、构建记录；
知识库和高级配置页面继续提供平台能力，新产品入口优先展示项目。

## 5. 仓库快照与版本模型

新增四类数据，复用已有文档版本、索引、任务事件和 ChatRun：

| 数据 | 关键字段 | 职责 |
|---|---|---|
| RepositoryProject | id、workspace_id、source_type、source_locator、active_build_id | 用户管理的项目 |
| RepositorySnapshot | id、project_id、commit_sha、file_manifest_key、storage_key | 固定提交的文件与哈希清单 |
| ProjectBuild | id、snapshot_id、kb_id、status、stage、config_snapshot、index_version_id | 一次可重试、可追溯构建 |
| DocumentationBundle | id、build_id、pages_manifest_key、generator_version、validation_report_key | 生成页面、Claims 和质量报告 |

证据通过既有 Document / DocumentVersion / CanonicalDocument / Chunk 持久化，
不额外创建一个拥有相同内容的独立证据数据库。代码领域证据是解析与查询时的表示。

第一版每个构建使用独立的内部知识库，项目通过 active_build_id 指向已发布构建。
这样现有索引激活不会提前覆盖其他构建，问答范围也能使用现有 KB/index 过滤。
构建数和清理策略需要记录；后续再按实测成本优化跨构建内容复用。

构建去重键包含工作区/项目、commit、生成器版本、分析器版本、指令摘要、
文档模型配置和索引配置摘要。秘密不参与可读快照。相同输入复用已成功构建；
显式强制重建可以新建 attempt，发布产物始终不可变。

### 两类入口的具体行为

- GitHub：只接受规范化的 `https://github.com/owner/repo` 仓库地址及单独的 ref 参数，
  以匿名方式确认公开可访问，解析 ref 为 SHA，再取固定内容；URL 不接受嵌入凭据。
- 本地：解析 HEAD 或指定 ref 为 SHA，再从 Git 对象导出。禁止直接遍历当前工作目录，
  避免读入未提交或未跟踪文件；原目录不 checkout、不写入。
- 两类来源都在受管目录准备可供 OpenWiki 使用的独立 Git checkout。生成前后检查 HEAD，
  来源快照清单保持不可变；OpenWiki 输出及其管理文件与原始来源分开归档。
- 本地引用通过项目内源码查看器打开，不假设仓库存在公开 GitHub 远程。
- Git 子模块、LFS 内容和其他语言第一版不递归扩展，报告覆盖缺口；缺少核心源码时不能
  把该项目宣称为完整支持。忽略真实环境密钥文件，配置说明优先读取示例文件。

## 6. 文档生产：封装 OpenWiki，验收产物

新增的三个主要能力端口：

- RepositorySnapshotPort：解析来源、获取固定提交、提供来源文件清单。
- RepositoryAnalyzerPort：分析 Python、原有文档与配置，输出规范化文档及覆盖报告。
- DocumentationGeneratorPort：接收快照和生成要求，返回文档产物引用、来源版本及执行报告。

生成端口第一版仅提供 OpenWiki 实现，不同时开发另一套生成器。
OpenWiki 的 Node/CLI 依赖留在基础设施层，应用层不感知其参数和文件布局。

执行顺序：

1. 获取固定快照，生成文件清单，并完成基础内容解析。
2. 在独立生成目录准备维护者导向的 brief，明确静态分析、核心流程、修改指南和来源要求。
3. 在固定版本、预配置 provider/model 的环境中，通过 `openwiki --print --init` 等
   非交互入口生成。具体参数先对固定安装版本验证；不能把上游 main 当稳定接口。
4. 收集页面、Claims、page manifest、运行结果与错误，转换为统一 DocumentationBundle。
5. 检查下列硬约束，生成语义质量与覆盖报告，再构建三源证据索引。
6. 仅当文档硬约束与索引均通过时发布 ProjectBuild，并原子切换 active_build_id。

生成器独立配置目录和子进程环境，按任务注入模型配置与凭据；不读取目标仓库自己的
`.env` 作为服务配置，也不把密钥写入快照、日志或前端。文档模型与问答模型可以不同，
两者都记录具体配置版本。限制生成时长与重试次数，超时结束所属进程树。
固定 OpenWiki 版本后检查其 repository 工具权限，确保任务不执行目标代码或测试；
这一要求不能仅靠 prompt 约束。

### 校验分两层

硬约束必须通过：页面/sidecar 可解析，所有页面来源提交一致且等于快照 SHA，
声明的来源文件和行号合法，内容版本及摘要匹配，必要导航入口存在。
逐页校验 gitHead，避免把混合版本汇总为一个空值后继续导入。
没有来源的概念性描述可以保留，但不能冒充已确认的仓库事实。

语义质量检查生成单独报告：关键结论是否由所引片段支持，目录是否覆盖维护任务，
模块间关键连接是否缺证据。模型评审作为辅助，首批真实仓库需要人工抽查；
仅检测到引用链接或 `verification` 字段不能证明事实正确。

当前 `openwiki/adapter.py` 会接收外部传入的 commit 并写入证据，必须先核对生成产物
原始版本，禁止用当前 commit 覆盖旧 Wiki 的实际来源版本。
原始 Claims 标记保存为 generator_verification；系统自身的版本、定位、支持性检查分开记录。

### 失败与发布

构建主状态为 queued / running / succeeded / failed / cancelled，stage 标明
snapshot / analyze / generate_docs / validate_docs / build_index / publish。
保存快照、已校验文档阶段、错误类型和 attempt，重放时复用已完成且输入未变的阶段；
进行中的 OpenWiki 原生 checkpoint 暂不恢复，CLI 失败后从固定快照重新生成。
沿用现有 Outbox、JobRunner 租约与 fencing token，所有阶段发布检查当前执行所有权。
重复 Worker 不得共享可写生成目录或覆盖已发布产物；重试只从已封存的 checkpoint 复制恢复。

生成失败明确显示“文档生成失败”，不能用两源问答可运行来冒充主目标完成。
已有成功构建继续可用；新项目没有成功构建时先显示失败、原因和重试入口。
新构建只有发布成功后才能成为默认问答版本，现有会话继续绑定原版本。

## 7. 三源证据与现有索引衔接

统一保留 source_code、project_doc、generated_doc 三类语义来源。
当前 `openwiki_wiki` 枚举可继续作为 generated_doc 的具体生成器来源，先不做无必要迁移。

每条证据至少携带：workspace_id、project_id、snapshot_id、build_id、commit_sha、
source_type、path、symbol、line_start/end、content_hash、origin_evidence_refs、检查状态。
配置和文档也保留原始文件及区间；生成章节和 Claim 保留全部来源，不只保留第一条引用。

文档与源码使用既有 CanonicalDocument；源码 AST 单元与 Markdown 章节映射到 DocumentBlock，
位置进入 source_location 和元数据。生成 Claim 关联来源 snapshot/path/line 范围，
再由适配器映射到实际持久化证据，保留独立的来源身份及索引身份。

当前 Python 解析器主要提取类和函数，还应覆盖 imports、模块级常量/语句、装饰器及
命令行/配置入口；长文件和长函数受控切分，避免漏掉启动或配置逻辑。
解析失败降级为带准确行号的文本块，并记录原因；未知结构不输出确定的调用图。

复用已有 dense 检索及融合管线，项目关键词检索读取授权 SQL 切片，并提升符号/路径词项权重。
这避免多 worker 各自的本地 BM25 文件不同步；当前关键词检索按单个构建扫描，后续优化需以测量为依据。
索引必须同时包含源码和文档，不能仅索引 Wiki。查询既有 workspace/KB/index 过滤
同时校验构建归属；向量、关键词及路径词项匹配均使用同一授权范围。
版本归属采用显式映射校验，不能只依赖 metadata 或“latest”标签。

去重只合并确认为同一内容/同一事实的单元。同路径同符号不代表内容重复；
不同事实都可能有用。候选之间不相似也不等于它们与问题无关。
源码事实、项目文档意图和生成解释分别保留，矛盾时展示来源差异并补查，不能盲目多数投票。

## 8. 自适应问答：证据需求与缺口驱动

只新增并注册一个代码项目工作流 `code_repo_v1`，复用现有检索、上下文装配和生成管线。
通用平台的 standard/adaptive 和旧 `/chat`、`/ask` 保持兼容，新项目产品入口统一选择新流程。
现有 Tree/MCTS 不作为第一版代码问答的必经路径；需要效果证据后再选择是否引入。

语义查询分析输出结构化 QueryPlan：意图、目标实体、路径/版本约束、需要确认的事实或关系、
首轮检索查询及来源偏好。JSON 校验失败时保守执行受限检索，不能直接生成仓库事实。
问候可以直接回答；“你好，这个项目怎么启动”仍包含仓库事实，必须检索。

```text
绑定项目构建与会话版本
  → 分析问题及待确认事项
  → 首轮混合检索，精确匹配路径/符号
  → 去重、区分实体、处理来源矛盾
  → 逐项检查证据支持程度
      ├─ 证据充分：生成有引用的答案
      ├─ 存在可检索缺口且仍有预算：针对缺口补查
      └─ 无新证据 / 预算耗尽：回答已确认部分，列出剩余缺口
  → 校验答案及引用，至多一次受预算约束的修复
```

初始预算建议为最多 3 轮、6 次后端检索、6 次模型调用，作为可配置开发默认值，
不承诺为已验证的最佳参数。查询分析、充分性检查、最终生成和修复全部计入统一预算；
若剩余预算不足，保留最终作答额度，输出已确认部分。多源并发调用也逐次计数。

当前充分性检查输出 sufficient、支持证据 ID、未确认事实 gaps 和可执行的 next_queries；
尚未提供逐项 requirement 的 covered/partial/missing 矩阵。高相似度只表示检索匹配，不能单独证明覆盖或真实性。
模型不得引用候选集合之外的证据；其 sufficient 是证据评估结果，不会改写确定性的来源验证状态。

停止原因包括 sufficient_evidence、no_new_evidence、round_budget/query_budget/model_budget、
invalid_plan_fallback、invalid_assessment、semantic_planning_unavailable 等可解释状态。
当前无收益以新证据 ID 判断，查询按规范化文本去重；缺口状态由模型评估，尚不做内容近似去重。
发现更多符号不必然代表取得进展，符号队列清空也不等于真实运行时调用图闭合。
无法静态解析动态分派时，明确指出边界。

回答引用必须绑定真正用于作答的证据，并核对行号范围与快照内容。
生成文档可作为解释入口，但关键实现结论追溯到原始源码/配置/测试；测试内容只能证明
测试意图或断言，不证明实际测试通过。证据仍不足时允许部分回答或提出必要澄清。
前端展示来源、待确认事项、补查摘要、轮数和停止原因，不展示模型私有推理过程。

## 9. API 与界面

保留既有 `/api/v1` 路由，新增项目资源：

| 方法与路径 | 用途 |
|---|---|
| POST /api/v1/projects | 创建 github/local 项目，校验输入 |
| GET /api/v1/projects | 项目列表及当前成功构建 |
| POST /api/v1/projects/{id}/builds | 解析指定 ref，异步构建，返回 202 与 build_id |
| GET /api/v1/projects/{id}/builds | 查看历史构建 |
| GET /api/v1/project-builds/{id} | 查询构建阶段、错误、版本和覆盖摘要 |
| GET /api/v1/project-builds/{id}/events | SSE 构建进度 |
| GET /api/v1/project-builds/{id}/docs | 文档目录及页面摘要 |
| GET /api/v1/project-builds/{id}/docs/{page_id} | 按已登记 ID 读取文档 |
| GET /api/v1/project-builds/{id}/source | 读取快照中的文件与行号，用登记路径定位 |
| POST /api/v1/projects/{id}/chat/runs | 绑定 build_id，创建既有 ChatRun |

问答继续使用现有 ChatRun 事件流；项目入口在服务端解析内部知识库/索引范围。
文档和源码读取都验证工作区与构建归属，文件路径在快照根目录内解析。
本地路径是后端机器路径，不是浏览器自动读取用户电脑；远程部署默认关闭该入口，
以后如需远程导入再增加上传方式，不混入首版。

项目详情默认进入文档阅读页，展示 commit、覆盖范围和未确认事项。
选中文档或源码可发起带上下文的提问；上下文仍作为证据输入而非系统指令。
配置页保留高级设置，普通流程仅要求仓库、ref 和文档语言，默认生成中文维护者文档。

## 10. 对现有实现的处置

| 现有位置 | 处置 |
|---|---|
| application/operations.py、任务与 Outbox | 复用重试、事件、租约；新增构建 handler 与聚合 ID 映射 |
| application/indexing.py、rag/pipelines | 复用版本化输入、索引构建和通用检索生成 |
| application/chat.py | 复用 ChatRun、配置快照、授权和 SSE；补项目构建绑定 |
| plugins/code_repo/evidence.py、parsers/ | 复用定位表示，补配置、imports、模块级内容和覆盖报告 |
| plugins/code_repo/openwiki/adapter.py | 复用产物读取，补严格版本检查及状态语义 |
| plugins/code_repo/router.py | 当前语义字段未参与判断，需接真实 QueryPlan 与保守降级 |
| plugins/code_repo/ircot.py | 当前是实体队列骨架，改为实际缺口、预算和增益控制 |
| plugins/code_repo/evidence_fusion.py | 保留硬约束，修正同实体即重复等简化规则 |
| adaptive_rag/、plugins/builtin.py | 作为旧平台流程保留，新产品不继续增加第三套通用执行框架 |
| backend/src/、api/legacy.py | 兼容保留，新增能力进入 backend/app |

能力声明必须反映可用状态。当前容器声明 `code_repo` 域，不代表 GitHub 导入、
文档生成及 code_repo 问答工作流已经可用。开发时区分 configured、available、ready。

## 11. 实施顺序与每阶段验收

### P1：项目与固定快照

实现模型、迁移、项目 API、两类来源及构建任务骨架。Git 操作只在受管目录发生。
验收：相同 commit 获得相同来源文件内容；未提交/未跟踪文件不进入快照；
本地原目录不变；失败可定位阶段；跨工作区读取被拒绝。

### P2：OpenWiki 生成与产物验收

固定版本、提供隔离运行配置、非交互执行、状态采集和维护者 brief。
复用并加固 adapter，保存完整页面、Claims、生成器元数据和检查报告。
验收：公开仓库和本地仓库均能生成文档；旧版本 Wiki、非法来源和混合提交被拦截；
超时/限流/部分生成可报告并重试；重复执行不覆盖已发布版本。
契约测试使用产物 fixture 和假进程；真实生成另做需要显式模型配置的人工试运行。

### P3：先完成文档产品闭环

实现进度页、文档阅读、固定提交源码查看和引用跳转、覆盖报告与历史构建。
验收：从输入仓库到阅读可追溯文档无需手工运行 CLI 或复制 Wiki 目录；
三类维护任务可在真实 Python 仓库上逐项核查。主目标未通过前不扩大问答算法复杂度。

### P4：三源索引与单轮问答基线

将源码、原有文档、生成文档导入现有规范化文档和索引管线，注册 code_repo_v1。
先跑单轮混合检索与引用回答，获得可比较的质量、延迟和调用成本基线。
验收：问题与引用绑定同一构建；源文件/符号查询命中；模型不能引用未提供证据；
新版本发布后旧会话仍使用旧版。

### P5：证据缺口驱动的自适应

接入结构化语义计划、充分性检查、针对缺口的补查和统一预算。
验收：跨文件问题能因缺口补查；单点问题不无故多轮；循环检索能停止；
未完成问题输出缺口，显示真实轮数和停止原因。

### P6：根据证据收敛旧架构

更新根架构文档、开发入口与能力声明，清理已确认无调用的重复适配层。
旧功能删除或迁移独立立项，并保持现有兼容性约束；先用业务闭环证明新边界有效。

## 12. 验证与质量判据

改动接口和实现时按仓库规范运行相应 platform 测试、Ruff、import-linter；
前端变更运行 pnpm test / pnpm build。单元和集成测试隔离模型、网络及 OpenWiki 进程。
本文是设计文档，本次不代表上述实现与检查已完成。

文档质量用真实维护任务抽查：任务覆盖率、关键事实支持率、引用有效性、遗漏/错误项，
同时记录生成耗时、模型调用与 token 用量。不以页面数量或生成器成功退出作为质量结论。
首批仓库选择小型纯 Python 项目、配置较丰富项目及跨模块流程项目，建立人工核查清单。
公开示例项目的名字不构成已评测记录。

问答对比固定单轮混合检索与自适应补查，使用相同仓库版本、模型和题目。
检查事实准确性、证据覆盖、无依据结论、调用成本和延迟；调参与最终验收问题分开。
只有自适应在复杂问题上取得可核查收益且成本可接受，才继续增加检索策略。

## 13. 参考与当前状态

- 本地已有骨架说明：[DESIGN.md](DESIGN.md)。该文件描述当前实现和实验状态。
- 平台分层与依赖：[../ARCHITECTURE.md](../ARCHITECTURE.md)。
- [OpenWiki 官方说明](https://github.com/langchain-ai/openwiki#how-it-works)：
  已核对文档生成、Grounded Claims、非交互运行、断点恢复和来源元数据能力。
- [OpenWiki repository 工具实现](https://github.com/langchain-ai/openwiki/blob/main/src/agent/docs-only-backend.ts)：
  已查看当前上游的读写和 shell 限制；实施时仍需固定并验证实际安装版本。

设计时尚未运行真实 OpenWiki 生成；后续业务实现及实际验证状态见下方实施入口。文档语义质量仍需真实验收。
# 实现入口（2026-12-14）

当前实现及任务状态见 [实施报告](../../specs/code-repo-projects/implementation-report.md) 和
[任务清单](../../specs/code-repo-projects/tasks.md)，运行步骤见
[quickstart](../../specs/code-repo-projects/quickstart.md)。

核心代码按 domain → application → infrastructure/API 组织；OpenWiki 校验和自适应策略在 code_repo 插件中。
ProjectBuildService 组合固定快照、生成/校验、规范化、现有索引与原子发布；ProjectService 管理授权和版本会话。
每个成功构建独占内部 KB，并记录固定 index_version_id；运行时显式解析此索引，而非随当前指针漂移。
外部进程统一使用无 shell、输出/时间有界的适配器。问答复用检索/生成管线，规划与证据评估均受调用预算约束。

引用定位校验不等于文档语义审核；当前报告明确记录 `semantic_review=not_performed`。
真实 OpenWiki 维护任务质量尚需配置模型后验收，不能用单元测试结果代替。
现在保留构建产物供恢复；自动回收、Git 对象库磁盘配额、远程分布式存储和跨项目问答不在本次实现范围。
