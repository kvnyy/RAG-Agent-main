# code_repo 域：代码仓库接手问答（对接开题定稿）

> 本文件记录已有骨架及实验接入状态。面向“公开 GitHub/本地仓库导入 → OpenWiki 文档生成
> → 证据缺口驱动问答”的目标架构与分阶段实施，见 [PROJECT_ARCHITECTURE.md](PROJECT_ARCHITECTURE.md)。

新增位置：`backend/app/plugins/code_repo/`，是平台当前唯一内置业务域，
不进入 `domain`/`application` 公共层。离线实验在 `experiments/code_repo/`。

## 1. 与开题三模块的对应

| 开题模块（RQ/假设） | 代码位置 | 当前状态 |
|---|---|---|
| 证据单元 e=(text, source_type, scope, version, locator, status) | `evidence.py` | 已实现，含行号级 `CodeLocator` 与幂等 `unit_id` |
| RQ1 结构感知路由（direct/single_hop/multi_hop） | `router.py` | 规则部分可测；LLM 语义分析挂点待第二阶段 |
| RQ2 证据四分类融合（不相关/重复一致/近名异实体/版本冲突） | `evidence_fusion.py` | 硬约束规则可测；`llm_judge_relation` 挂点未实现 |
| RQ3 代码实体 IRCoT + 无参考答案停止 | `ircot.py` | 控制器骨架（访问去重、三停止信号、预算兜底），检索器依赖注入 |
| 难点三 行号级引用回链校验 | `citation_validator.py` | 已实现，含文件级降级退路 |
| 知识库构建（源码 AST + Markdown 章节） | `parsers/` | 已实现，纯标准库 |
| OpenWiki 接入 | `openwiki/adapter.py` | 已按 0.9.x 真实 schema 实现并在官方 dogfood 产物上验证（见第 3 节） |
| pilot 最小管线（BM25 两条件） | `experiments/code_repo/run_pilot.py` | dry-run 已跑通；真实 API 配 key、装 rank_bm25（已装）后即可实跑 |

## 2. 设计纪律

1. **定位元数据只在切分阶段写入**，检索/重排/生成只透传，保证引用可回链。
2. **硬约束优先于语义**：版本、路径、符号签名冲突不允许被相似度覆盖，错误合并比漏检更危险。
3. **OpenWiki 是可选第三源**：目录缺失或无 Markdown 页面时 `probe()` 显式报不可用，
   自动退回源码 + 原有文档两源，`manifest` 记录实际启用来源与原因。
4. **配置冻结**：`pilot_requests.example.yaml` 复制为 `pilot.yaml`（已 gitignore）后填写；
   模型写死具体快照、禁用 latest/auto，API key 只走环境变量 `CODE_REPO_API_KEY`。
5. **pilot 题目与正式测试集物理隔离**：pilot 题不进入正式集，避免在正式集上调参泄漏。

## 3. OpenWiki 真实接入（2026-12-14 已核实，Node CLI，非 Python 包）

实测结论（克隆 `langchain-ai/openwiki` 并 `npm i -g openwiki`，本机 Node v24.9.0）：

- **形态**：TypeScript/Node CLI（`bin: openwiki`），不是 PyPI 包；PyPI 上的同名 `openwiki` 是无关项目，勿装。
- **产物落盘**在被分析仓库内的 `openwiki/`：
  - `openwiki/<分类>/<页>.md`：带 YAML front matter（含 `sources: repo://...`）的页面；
  - `openwiki/.claims/<同路径>.json`：Grounded Claims sidecar，`schemaVersion=1`，
    `claims[].statement` + `claims[].evidence[].resource`，resource 形如
    `repo://src/path.ts#L1-L34`（带行号）或文件级 `repo://src/path.ts`；`verification` 存在即页面已核验；
  - `openwiki/.page-manifest.json`：每页 `gitHead`（固定提交）、`pageVersion`、`completedBy`；
  - `index.md`/`INSTRUCTIONS.md` 等导航页无 sidecar，属正常。
- **适配器** `openwiki/adapter.py` 纯文件离线读取同一份 wiki（不依赖 Node/MCP 会话）：
  有 sidecar 走真实 schema（页面章节单元 + Claim 事实单元，Claim 取首条证据做行号级主定位，
  全部资源坐标存 `metadata.evidence_resources`）；无 sidecar 退回 Markdown 回链容错；目录缺失退回两源。
- **真实验证（零 API）**：在官方仓库自带 dogfood 产物上，适配器解析出 783 个 Claim 单元，
  携带的源码资源坐标总数 **1818，与 sidecar 原始 evidence 条数精确相等**；样例回链文件与行号真实存在；
  BM25 建索引后英文符号查询命中正确的行号级证据。

### 在 pluggy/requests 上生成 wiki（需在你自己的终端，TUI 要真实 TTY）

CLI 是 Ink 交互程序，非交互 shell 无法跑向导。配置走 `~/.openwiki/.env`，接 OpenAI 兼容端点（你的 coding 套餐）：

```env
OPENWIKI_PROVIDER=openai-compatible
OPENAI_COMPATIBLE_AUTH=api-key
OPENAI_COMPATIBLE_BASE_URL=<你的套餐 base_url>
OPENAI_COMPATIBLE_API_KEY=<你的 key>
OPENWIKI_MODEL_ID=<写死具体型号快照，禁用 latest/auto>
```

然后在固定提交的目标仓库内：

```sh
cd <repo> && git checkout <冻结的 commit>
openwiki --init          # 交互式选 provider（已由 .env 预置），生成 openwiki/
# 非交互/CI 可用：openwiki --print --init（stdin 非 TTY 时自动走 print 模式）
```

生成后把 pilot 配置的 `wiki_root` 指向 `<repo>/openwiki` 即启用三源；适配器自动读取，
并可用 `.page-manifest.json` 的 `gitHead` 与冻结提交核对，不一致则在论文中标注版本漂移。

### 退路（仍保留）

OpenWiki 生成失败（额度/网络/工具问题）时，`wiki_root` 留空即自动锁定源码+原有文档两源，
17 个契约测试与 pilot 不依赖 OpenWiki 也能完整运行；论文如实记录工具失败与替代方案。

## 4. 下一步（第二阶段启动项，当前骨架不含）

- ~~`pip install rank_bm25`~~（2026-12-14 已装，BM25 检索测试已由 skip 转 pass）
- 克隆 requests 到 `experiments/code_repo/repos/`，固定提交哈希，配 `CODE_REPO_API_KEY` 与 pilot.yaml 实跑
- 在目标仓按第 3 节生成 OpenWiki，把 `wiki_root` 指向 `<repo>/openwiki` 启用三源
- 接入 BGE（ModelScope 下载）与 FAISS-CPU，形成 BM25+向量混合检索
- 实现 `llm_judge_relation` 与路由的 LLM 语义分析挂点，复用平台 `ChatModelPort`
- 在 `container.py` 注册 `code_repo.routing` 等阶段，激活 `pilot_workflow()`
