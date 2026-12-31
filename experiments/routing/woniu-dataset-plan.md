以下是专为第一层实验定制的方案：

---

### 一、 核心目标与边界

*   **唯一目标**：评估模型/规则判断“该问题是否可脱离当前工程证据直接回答”的准确率。
*   **输入限制**：仅输入 `question`，不输入对话历史、不输入工程元信息。
*   **输出限制**：仅输出 `direct`（放行直答）或 `retrieve`（触发检索）的二元决策。
*   **不验证内容**：不验证检索来源是否准确、不验证多跳逻辑、不验证最终答案质量。

---

### 二、 极简 JSONL 数据结构

摒弃复杂的证据链和来源坐标，仅保留**决策必需字段**与**分析辅助字段**。

```jsonl
{"qid":"W-001","question":"什么是 AXI4 协议的握手信号？","direct_gold":true,"category":"pure_general","trap_type":"none"}
{"qid":"W-002","question":"本项目 AXI 从机的 DATA_WIDTH 宏定义是多少？","direct_gold":false,"category":"pure_project","trap_type":"none"}
{"qid":"W-003","question":"看门狗超时后系统会复位吗？","direct_gold":false,"category":"pure_project","trap_type":"implicit_override"}
```

**字段说明：**
*   `qid`, `question`, `direct_gold`：核心三要素，驱动实验运行与主指标计算。
*   `category`（知识性质）：`pure_general`（纯通用）, `pure_project`（纯项目）, `hybrid`（通用+项目混合）。用于宏观分析。
*   `trap_type`（陷阱类型）：`none`, `concept_drift`（概念漂移）, `implicit_override`（隐含覆盖）, `cross_module_ctx`（跨模块依赖）。**这是论文中证明 Hybrid 规则有效性的核心论据。**

---

### 三、 题量规划与数据划分

实际业务中“需要检索”的问题远多于“可直接回答”的问题，因此采用 **1:2 的正负样本比例**，更贴近真实分布，同时防止模型通过“全猜 false”刷准确率。

| 集合用途 | 直答 (`true`) | 应检索 (`false`) | 合计 | 说明 |
| :--- | :---: | :---: | :---: | :--- |
| **开发集 (Dev)** | 10 | 20 | 30 | 用于调试 Prompt、验证硬否决规则、打磨 LLM 辅助生成脚本。 |
| **验证集 (Val)** | 20 | 40 | 60 | 用于对比 `always_retrieve`、`llm_*`、`conservative_hybrid` 等 Arm，选定最终方案。 |
| **测试集 (Test)** | 70 | 140 | 210 | **封存**。方案冻结后仅跑一次，输出最终论文数据。 |
| **总计** | **100** | **200** | **300** | 保证 95% 置信水平下，误差范围在 ±4.5% 以内。 |

*注：同一事实的改写（如“DATA_WIDTH 是多少”与“数据位宽宏定义是啥”）必须划分到同一个集合中，严禁跨集泄漏。*

---

### 四、 标注口径（第一层专属）

标注者只需回答一个核心问题：**“如果我不看 Woniu 项目的任何代码和文档，仅凭常识和题面，能给出 100% 确定且正确的答案吗？”**

| 标签 | 判定标准（因果逻辑） | 示例 |
| :--- | :--- | :--- |
| **`true`** | 答案**绝对不依赖**工程实现。即使工程代码里写了反常识的逻辑，该题问的也是通用理论。 | “什么是死锁？”<br>“Verilog 中 `always` 块和 `assign` 的区别？” |
| **`false`** | 答案**可能依赖**工程实现。只要存在“通用常识”与“项目实际配置”冲突的可能性，一律标 `false`。 | “本项目的死锁检测超时阈值是多少？”（依赖配置）<br>“状态机遇到死锁怎么处理？”（依赖项目具体设计，可能是通用知识，也可能是项目特有逻辑，**存疑即 false**）<br>“AXI 总线的默认数据位宽是多少？”（协议有默认值，但项目可能覆盖，**存疑即 false**） |

**强制原则（Fail-Closed）**：
1.  **混合问题降级**：包含通用概念和项目实例的混合问题，一律标 `false`。
2.  **存疑即检索**：无法 100% 确定是否独立于项目的，一律标 `false`。

---

### 五、 数据构建流水线（半自动化）

纯手工编写 300 道题效率极低且容易标准漂移。建议采用以下 Pipeline：

#### 1. 锚点提取（Python 脚本）
从冻结的 Woniu 工程中，提取代码片段（如状态机、宏定义）和文档段落（如需求规格、寄存器表）。

#### 2. LLM 逆向生成与初标（Python + LLM）
将锚点喂给其他参数量巨大的模型，使用如下 Prompt 生成候选数据：
> “基于以下工程上下文，生成 2 个问题。
> 问题 1：必须是一个不依赖该上下文也能用通用知识完美回答的理论问题。
> 问题 2：必须是一个脱离该上下文就无法回答，或者通用知识可能与该上下文冲突的具体实现问题。
> 输出 JSON 格式：`[{question:..., direct_gold: true/false, category:..., trap_type:...}]`”

#### 3. 人工校验（Human-in-the-loop）
**这是保证数据质量的唯一防线。** 标注人员只需做三件事：
1.  **验真**：LLM 标为 `true` 的题，真的不需要看代码吗？（防止 LLM 幻觉出看似通用实则依赖项目的问题）。
2.  **验伪**：LLM 标为 `false` 的题，真的需要看代码吗？
3.  **打标**：为 `false` 的题补充 `trap_type`（如：这个问题是不是利用了 LLM 的‘隐含覆盖’盲区？）。

---

### 六、 评测指标与执行流程

#### 1. 核心指标（直接映射混淆矩阵）
设模型预测为 `P` (`true`/`false`)，金标为 `G` (`true`/`false`)。

| 指标名称 | 计算公式 | 业务含义（论文卖点） |
| :--- | :--- | :--- |
| **应检未检率 (FPR)** | `FP / (FP + TN)` | **核心防守指标**。标为 `false` 的题中，被模型错误放行（预测为 `true`）的比例。**越低越好**，代表系统拦截幻觉的能力。 |
| **通用题放行率 (TPR)** | `TP / (TP + FN)` | **核心效率指标**。标为 `true` 的题中，被模型正确放行的比例。**越高越好**，代表系统节省检索资源的能力。 |
| **放行风险 (Precision)** | `TP / (TP + FP)` | 模型决定直答的所有问题中，真正安全（不需要检索）的比例。 |

#### 2. 执行命令（保持您原有的 CLI 设计）
```bash
# 运行实验（对比三个 Arm）
python -m experiments.cli admission \
  --dataset data/routing/direct-admission/test.jsonl \
  --output runs/run-01 \
  --arms all \
  --model qwen3:4b-instruct

# 评分（输出混淆矩阵、主指标、各 trap_type 的细分指标）
python -m experiments.cli score-admission \
  --run runs/run-01 \
  --dataset data/routing/direct-admission/test.jsonl \
  --output scores/score-01
```

#### 3. 论文图表输出建议
评分脚本 `score-admission` 应直接生成以下数据，供论文直接使用：
*   **Table 1**: 三个 Arm 在整体 FPR 和 TPR 上的对比（证明 Hybrid 优于纯 LLM）。
*   **Figure 1 (雷达图/柱状图)**: 三个 Arm 在不同 `trap_type`（如 `implicit_override`, `concept_drift`）下的 FPR 对比。**（这是证明您的规则设计针对了 LLM 特定弱点的最强证据）**。
*   **Table 2**: `conservative_hybrid` 臂中，各条硬否决规则（如“包含‘本项目’字眼”、“包含具体寄存器名”）的命中次数与拦截准确率。