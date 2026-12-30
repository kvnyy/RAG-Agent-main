# RQ1：来源路由与首轮检索

**假设：** 在相同候选预算下，按题意限制来源能减少错源，并提高必要角色与证据组覆盖；也可能因为漏选来源或配额切分而退化。

```text
python -m backend.cli build-rq1 --source-root data/论文数据集 --authoring data/rq1/authoring/woniu-v1.json --output data/rq1/woniu-v1
python -m backend.cli routing --dataset data/rq1/woniu-v1/dataset.json --output data/rq1/woniu-v1/run-01
python -m backend.cli score --run data/rq1/woniu-v1/run-01 --dataset data/rq1/woniu-v1/dataset.json --output data/rq1/woniu-v1/score-01
```

`--arms rq1`是默认值，运行 `fixed_single_round`、`heuristic_routed`、`adaptive_rag_3way`、`rowen_trigger`四组。`--arms legacy`保留旧版 `global` / `routed`两臂作兼容对照。

## 目录约定

```text
data/rq1/
  authoring/woniu-v1.json      # 手写输入：语料列表 + 题目
  woniu-v1/
    dataset.json               # 唯一数据文件：files + questions + gold
    run-01/rows.jsonl          # 运行结果（每行一个题/臂）
    run-01/arms.json           # 本次运行的臂列表
    score-01/coverage.json     # 四个核心指标
```

`dataset.json` 建好后不改；`run-*` / `score-*` 每次新建、不覆盖。

##数据集构建

原始语料位于 `data/论文数据集`，先从 `论文数据集地图.md`和 `90_Excluded_Manifest`整理出显式 allowlist的 `authoring`文件，再用 `build-rq1`生成冻结数据集。

`authoring` 文件是最小格式，只保留实验必需字段；`snapshot` 名由 authoring 文件名（去掉 `.json`）推导，不需要手写：

```json
{
  "sources": [
    {"id": "WONIU-MAIN", "path": "01_Core_Woniu/01_Code/MCU_MAIN/main.c",
     "role": "code", "encoding": "gbk"}
  ],
  "questions": [
    {"qid": "RQ1-WONIU-S01", "question": "...",
     "route_gold": "single_hop", "roles": ["code"],
     "groups": [[{"source_id": "WONIU-MAIN", "unit": "line", "start": 84, "end": 100}]]}
  ]
}
```

必须字段：`qid / question / route_gold / roles / groups`。`format` 和 `revision` 优先取 source 中给出的值，省略时分别按文件后缀推导和默认 `"1"`。`roles` 为空可省略；`groups` 为空可省略，但两者都不能缺失于非 direct 题。

`build-rq1` 会：

- 按后缀推导 source 的 `format`（`.c/.h`、`.md`、`.txt`、`.docx`），`revision` 默认 `"1"`；
- 记录每个 source 的原始路径与 `sha256`；
- 校验 `route_gold` 为 `direct / single_hop / multi_hop`；
- 校验每个 evidence group 坐标被原始语料覆盖；
- 写出唯一产物 `dataset.json`，内含 `files`、`questions`、`gold` 和 `questions_sha256`。

当前 `backend/corpus.py`原生支持 `c / markdown / text / docx`。原始数据中的 xlsx、pdf、json、uvproj/uvprojx和 legacy doc不能直接进入正式 RQ1快照：需要时先做受控规范化并保留原路径、原哈希和坐标映射，或第一版先排除。

## 实验设计

### 对照方法（Baselines）

在统一生成模型与候选数上限下，对比以下检索路由策略：

- **固定单轮检索增强生成：** 所有问题统一触发一次检索，不区分直接回答、单轮或多跳。
- **Adaptive-RAG：** 按问题复杂度选择直接回答、单轮检索或多跳检索。
- **Rowen：** 仅比较是否触发检索，不比较来源选择粒度。

实现状态：

- `fixed_single_round`：全局 top-K，固定预测 single_hop，不预测来源。
- `heuristic_routed`：沿用 `global` / `routed`关键词规则与来源角色配额；retrieve分支当前映射为 `single_hop`，不冒充三分类分类器。
- `adaptive_rag_3way`：当前为可运行的关键词三分类基线（direct / single_hop / multi_hop），后续可替换为固定模型的结构化三分类。
- `rowen_trigger`：二分类触发基线，只报告触发指标；三分类指标记为 N/A，不虚构 single_hop / multi_hop标签。

所有 RQ1 arms使用同一份 BM25结果、同一 K（默认5）和同一冻结语料。`fixed_single_round`与 `rowen_trigger`使用全局选择；`heuristic_routed`与 `adaptive_rag_3way`使用来源角色配额选择。跨来源不自动解释为多轮；无候选的角色不从其他来源补位；重复坐标不占槽位。

### 主实验（Main Experiment）

主实验比较三种回答路径的选择：**直接回答、单轮检索、多跳检索**。

- 三路由整体效果使用 **路由宏平均 F1（Routing Macro-F1）**。
- 将“直接回答”与“需要检索（单轮或多跳）”合并成二分类后，额外比较 **检索触发二分类 F1** 和 **应检未检率（Missed Retrieval Rate）**。
- 对带来源角色标注的工程题，比较 **必要来源召回率（Required Source Recall）**。
- 对可回答的检索题，比较 **首轮证据召回率（First-round Evidence Recall@K）**，并按单轮题与多跳题分层统计。

### 消融实验（Ablation Study）

- **移除 Wiki 页面上下文：** 检验页面级语境是否帮助路由与来源判断。
- **改用固定来源配额：** 检验自适应来源选择相对固定配额的贡献。
- **禁用直接回答路径：** 检验直接回答能力对整体路由效果和多余检索的影响。

## 评估指标

| 评估指标 | 基本定义 | 适用题型 / 用途 |
| --- | --- | --- |
| **路由宏平均 F1（Routing Macro-F1）** | 分别计算直接回答、单轮检索、多跳检索三种路径的 F1，再对三类取平均 | 所有路由题；三种路径同权重衡量整体分类效果 |
| **检索触发二分类 F1（Retrieval-trigger Binary F1）** | 将单轮与多跳合并为“需要检索”，与“直接回答”组成二分类后计算 F1 | 所有路由题；专门衡量是否应该触发检索 |
| **应检未检率（Missed Retrieval Rate）** | 需要检索的题被错误分入无检索路径的比例 | 项目证据题；检验直接回答是否越界 |
| **必要来源召回率（Required Source Recall）** | 路由选中的必查来源数 ÷ 标注的必查来源总数 | 有来源标注的题；检验是否漏选原文来源 |
| **首轮证据召回率（First-round Evidence Recall@K）** | 首轮检索前 K 个候选覆盖的必要证据比例；K 为候选数上限 | 可回答的检索题；按单轮与多跳分层 |

核心指标与 `coverage.json`字段对应关系：

| 指标 | coverage.json字段 |
| --- | --- |
| 路由宏平均 F1 | `routing_macro_f1`，附带 `routing_per_class`和 `routing_confusion_matrix` |
| 应检未检率 | `missed_retrieval_rate`，附带 `must_retrieve_questions`和 `missed_retrieval_questions` |
| 必要来源召回率 | `required_source_recall`（仅预测来源的 arms报告；其他 arm为 `null`） |
| 首轮证据召回率 | `first_round_evidence_recall_at_k`，并附单轮/多跳分层字段 |

辅助诊断字段：`retrieval_trigger_binary_f1`、`retrieval_trigger_f1`、`unnecessary_retrieval_rate`、`macro_evidence_recall`、`retrieved_role_recall`。`rowen_trigger`不报告三分类 `routing_macro_f1`（为 `null`），不虚构 single_hop / multi_hop预测。

其中，首轮证据召回仍沿用当前坐标级判定：对有必要证据组标注的每题计算「命中组数／必要组数」，再作平均；同时保留整题找齐数。没有坐标金标的题不进入证据召回分母。命中组允许多个等价地点，任一地点的坐标被同源片段完整覆盖即视为命中。

## Woniu pilot

已用 `data/rq1/authoring/woniu-v1.json` 跑通 5 题平衡 pilot（direct 1 / single_hop 3 / multi_hop 1）。命令：

```text
python -m backend.cli build-rq1 --source-root data/论文数据集 --authoring data/rq1/authoring/woniu-v1.json --output data/rq1/woniu-v1
python -m backend.cli routing --dataset data/rq1/woniu-v1/dataset.json --output data/rq1/woniu-v1/run-01
python -m backend.cli score --run data/rq1/woniu-v1/run-01 --dataset data/rq1/woniu-v1/dataset.json --output data/rq1/woniu-v1/score-01
```

pilot 结果仅用于验证流水线连通性，不作为论文正式结论：`fixed_single_round` 宏 F1 0.25，`heuristic_routed` 0.619，`adaptive_rag_3way` 1.0，`rowen_trigger` 无三分类指标；首轮证据召回 0.5–0.625。

## 边界

当前关键词规则仍只是可运行基线，不代表已经实现完整的语义路由或混合向量召回。概念题目前只记录直接路径，不在本检索实验中生成答案。首轮排名由各对比臂共享时，不把共享耗时计作多个独立请求延迟。正式三路由实验需要在统一模型、统一候选预算和统一题集条件下执行，并弃用 pilot 这类小样本结果；正式数据集应人工扩充到三类标签均有足够样本。

消融实验（去 Wiki上下文、固定来源配额、禁用 direct路径）目前是协议定义，尚未在 `backend/routing.py` 中实现独立 arms；需要时应在现有三个 RQ1 arms之外增加配置式消融，保持 snapshot、questions、K 和 retriever一致。
