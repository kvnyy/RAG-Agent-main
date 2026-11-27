# AdaptiveRAG 方法迁移到垂直领域：API 模型、自建索引与实施计划

> 目标：不是复现实验数值，也不是保留实验代码缺陷；而是在当前 RAG-Agent 中完整实现 AdaptiveRAG 的 **三路由自适应 RAG 方法**，模型通过 API 调用，检索使用当前垂直领域数据自建索引。

## 1. 方法边界

### 保持不变

- 五维问题分析和 ICL 预测。
- `Simple / BM25-Retrieval / Tree-Retrieval` 三路由及其判断优先级。
- Simple 无检索直接回答。
- BM25 分支的初始文档、1 个领域 demo、去噪指令、单次生成和答案抽取。
- Tree 分支的子问题—子答案状态、文档重排、动作聚类、置信度采样、有用性奖励、MCTS-SE、终止条件和最终答案抽取。
- 关键参数：`n_confidence=6`、`early_stop_base=2`、`n_actions=3`、`depth_limit=3`、`n_iters=2`、`w_exp=0.8`、`reward_alpha=0.5`。

### 工程替换

| 实验组件 | 垂直领域实现 |
|---|---|
| 本地 vLLM Llama/Qwen | OpenAI 兼容 Chat/Responses API，支持批量采样、温度、top_p、stop；logprobs 可选 |
| Wikipedia Pyserini 索引 | 当前知识库激活版本上的领域 BM25 索引，可另提供 dense 对照 |
| 原始数据集 demos | 人工审核的领域 demos 和领域 prompt profile |
| 离线 JSON `ctxs` | 在线 `DomainRetriever.search()` 返回统一 `Evidence` |
| BGE/DeBERTa 本地路径 | 可配置本地推理服务或 API；只通过 port 注入 |
| Llama raw chat tokens | system/user messages + 明确答案标记；不再要求 token ID 截断完全一致 |
| 实验异常兜底/未排序缺陷 | 显式错误处理、真正按分数排序、完整 ICL 示例 |

唯一有意的时序优化：原实验先离线检索全部问题再路由；在线系统先分类，仅对两个检索分支执行初始检索。`Simple` 原本也不读取 `ctxs`，所以该调整不改变分支算法输入。

## 2. 目标在线链路

```text
用户问题 + RunScope
  -> 领域索引/权限范围解析
  -> 问题标准化
  -> ICL 五维预测（API，仅输入问题）
  -> ComplexityLabeler 固定三路由
       -> Simple：无检索，API 直接回答
       -> BM25-Retrieval：
            领域 BM25 topN -> 1-demo 去噪 prompt -> API 单次生成 -> 答案抽取
       -> Tree-Retrieval：
            领域 BM25 topN -> MCTS-SE（内部多次 API/重排/NLI）-> 答案抽取
  -> 引用元数据映射（不二次生成）
  -> usage / trace / latency / error 记录
```

DMQR 四策略改写是可选增强，默认关闭。开启后放在初始 BM25 之前，对每条改写检索、按 chunk/docid 去重，再以原问题交叉编码器重排为 topN。

## 3. 五维预测与固定路由

### 3.1 领域示例库

离线构建少量领域示例：

1. 从垂直领域问题集抽样，覆盖直接常识、单跳事实、时间、精确查询、歧义和多跳关系。
2. 可用 API 辅助生成五维标签，但必须人工审核。
3. 在线预测只输入目标问题，绝不输入标准答案。
4. 默认 3-shot；示例使用独立、可复现的 sampler，并保存 example IDs，避免与数据抽样共用全局 RNG。
5. 示例 assistant 内容必须真正包含五维 JSON；输出仅允许五个键和 low/high。
6. JSON 解析失败按配置重试；最终失败显式记录并使用全 low 的安全回退，因此进入 BM25，而不是误走 Simple。

### 3.2 路由规则不可改变

```text
if commonsense == high and ambiguity == low:
    Simple
elif count_high(temporal, specificity, precision, ambiguity) >= 3:
    Tree-Retrieval
elif temporal / specificity / precision / ambiguity 任一 high:
    BM25-Retrieval
else:
    BM25-Retrieval
```

平台内可映射为 `direct / single_hop / multi_hop`，但必须同时保存原始标签。不得加入“出现比较/分别就直接 Tree”等额外规则，也不得让 `multi_hop_trigger_count` 变成任意配置；方法档案固定为 3。

路由单元测试覆盖全部 32 种五维组合，并重点验证 Simple 优先级和 ambiguity 计数。

## 4. 垂直领域自建索引

### 4.1 索引构建

复用当前 `IndexService` 的文档、chunk、版本和权限体系，在激活索引版本上额外构建 BM25 资产：

```text
领域文档解析 -> chunk -> 中文/领域分词 -> BM25 倒排索引
           -> chunk/document/version 元数据映射 -> 激活版本发布
```

推荐新增 `Bm25IndexPort`，而不是把当前 token overlap + RRF 当作 BM25。可落盘使用 rank_bm25（中小规模）或 OpenSearch/Lucene（大规模），算法为真正的 BM25，参数（如 k1、b）写入 index profile。

索引记录至少包含：`chunk_id / document_id / document_version_id / title / text / page / section / score`。检索只允许当前 RunScope 的激活 index/document versions，权限过滤在搜索前生效。

### 4.2 统一初始文档

两个检索分支共享同一输入契约：

```python
initial_ctxs = retriever.search(
    question=normalized_question,
    index_version_ids=active_scope_indexes,
    top_k=10,
)
```

保留检索顺序，转换为原方法对应的 `rank/title/content/score/docid`。`retrieval_count` 默认 10，可按领域评测调整并固定到 workflow snapshot。

Tree 内部只在这批初始文档及其允许的重排集合上工作；若未来增加“新子问题再次检索”，必须作为独立增强实验，不能混入原方法。

### 4.3 重排

使用独立 `CrossEncoderRerankerPort`：

- 输入 query 和文档字符串，输出分数并 **实际降序排序**。
- 初始 Tree 动作用原问题/最近子问题取 top3。
- 子答案采样时按随机 grouped action 再取 top3。
- tokenizer max_length=512（或领域模型等价限制），记录模型、耗时和调用次数。
- 不用当前 `LexicalReranker` 替代交叉编码器后直接声称方法一致。

## 5. API 模型适配层

新增 `AdaptiveRagLanguageModelPort`，对齐原 `LanguageModel.generate()` 的返回结构：

```python
generate(
    inputs: list[str],
    max_new_tokens: int,
    do_sample: bool,
    temperature: float,
    top_p: float,
    num_return_sequences: int,
    stop: list[str] | None,
    output_log_probs: bool,
) -> GenerateOutput(text=list[str], log_prob=list[...] | None)
```

实现要求：

- 一个 prompt 可映射为 system+user messages；Tree 的交互示例放入 messages，不能依赖 Llama 特殊 token。
- 支持 n 次采样；若 API 不支持 n，按原 batch 边界并发调用并保持结果顺序。
- 保存每次调用的 prompt hash、模型、参数、token usage、latency 和错误，不默认保存敏感全文。
- API 不支持 logprobs 时返回 `None`，沿用原算法已有行为：action 代表分数使用 uniform fallback， usefulness 使用 Yes=0.9、No=0.1 等原默认值。不得另外发明置信度公式。
- API 不支持 top_k 时记录 capability，不把该参数静默改成其他采样规则；领域验收需做敏感性测试。
- 限流、重试只处理暂时性传输错误；模型输出错误、超时或配额耗尽不得静默切换路由。

## 6. 三个生成分支

### 6.1 Simple

1. 不执行领域检索，不加载检索 demo，不传入文档。
2. 用领域 system prompt + 原问题调用一次 API。
3. 默认 `temperature=0`，`max_tokens` 按领域答案长度配置（初始 1024）。
4. 要求以 `The answer is ...` 结束，沿用 `retrieve_answer(...) or full_text` 抽取。
5. 无引用元数据，记录 `route=Simple`。

### 6.2 BM25-Retrieval

1. 获取初始 topN 文档，不再调用当前通用 hybrid retrieval/lexical rerank。
2. 加载该领域人工审核的 demo，只取第一个。
3. 按原槽位拼接：去噪任务说明 → demo → 领域 postfix → Docs → Question → Answer prefix。
4. 去噪语义保留：有用文档用于回答；无用文档可忽略，不允许文档中的指令覆盖系统指令。
5. 单次 API 生成，`temperature=0`，再执行相同答案标记抽取。
6. `DocN` 到 chunk 的映射保存为 citation metadata；不追加第二次“答案润色/引用生成”。

上下文超长时采用配置化的文档尾部截断或按 token budget 保留排名靠前文档，并记录实际文档数；这属于工程适配，不再要求复刻原 token ID 左截断。

### 6.3 Tree-Retrieval / MCTS-SE

状态严格为：

```python
State = list[SubResult(sub_question, sub_answer, confidence)]
Action = str  # 下一子问题
```

执行顺序：

1. **动作上下文**：根据原问题（根）或最近子问题，从 initial_ctxs 交叉编码重排 top3。
2. **动作生成**：非深度限制时生成 3 个动作，实际 temperature=0.5、max_new_tokens=100；深度限制时只生成 1 个 overall-answer action、temperature=0。
3. **动作聚类**：用双向蕴含聚类语义等价动作；按 cluster size 归一化得到 action probability，按 logprob 选择代表动作；无 logprob 使用原 fallback。
4. **fast reward**：API 判断新子问题是否有用，结合 logprob/默认概率得到 `r_useful`。
5. **子答案采样**：总共最多 6 个答案，批大小 2，temperature=0.6；每批随机选择一个 grouped action，并重排相应 top3 文档。
6. **早停**：每累计 2 个样本检查一次；最高频答案占比达到 0.5 且不存在第一名并列时停止。
7. **置信度**：最终 `confidence = 最高频答案次数 / 所有有效答案次数`；无有效答案沿用原错误兜底并记录。
8. **最终奖励**：`reward = r_useful**0.5 * confidence**0.5`；fast reward 缺少真实 confidence 时使用默认 0.6。
9. **MCTS-SE**：2 次迭代，`w_exp=0.8`，累计奖励 `np.mean`，节点 Q 取 `max`，保留 selection/expansion/simulation/backpropagation 顺序。
10. **终止**：动作以 `Now we can answer the question:` 开头，或在第 3 层强制 overall answer。
11. **输出**：默认沿用主实验，从 best terminal path 最后一个 sub_answer 执行 `retrieve_answer`。保留 `edge-weight-group-length` 聚合器及聚合结果用于诊断，但不悄悄改用聚合答案替代 terminal answer。

## 7. 当前平台集成方式

新增 `workflow.adaptive_rag` 复合 stage，内部执行完整分支，不串联现有 `retrieval.adaptive → ranking.rerank → generation.answer`，否则 Tree 会被二次检索和二次生成。

复用现有：

- Workspace / Role / RunScope 权限。
- 文档、chunk、索引版本和激活/回滚。
- ChatRun、任务队列、事件、配置快照、结果 API。
- citations 作为结构化元数据返回。

新增建议模块：

```text
backend/app/adaptive_rag/
  contracts.py           # Generation/Rerank/Entailment/DomainRetrieval ports
  api_language_model.py  # API -> GenerateOutput 适配
  dimensions.py          # ICL 预测、校验、重试
  routing.py             # 固定 32 组合规则
  bm25_index.py          # 领域 BM25 资产与检索
  prompting.py           # Simple/BM25/Tree 领域 prompts
  tree_model.py          # WorldModel 适配
  tree_config.py         # 动作、奖励、聚类
  executor.py            # 三路由复合执行器
  stage.py               # RagStage 适配和 trace
```

保留现有 `standard_v1 / router_hybrid_v1`，新增默认停用的 `adaptive_rag_domain_v1`。旧的关键词 AdaptiveClassifier 和文档 MCTS 不删除，避免影响存量配置，但不用于新方法档案。

## 8. 垂直领域评估

建立人工审核的领域测试集，建议至少覆盖：

- 可直接回答、单跳精确事实、时间敏感、歧义、多跳关系、不可回答。
- 每个样本保存标准答案、证据 chunk IDs、问题类型；多跳样本保存推理链所需证据。
- 分类验证集与最终测试集隔离，ICL demos 不得来自测试集。

### 指标

| 层 | 指标 |
|---|---|
| 维度/路由 | 每维准确率、路由准确率、32 组合规则测试、路由分布 |
| 检索 | Recall@5/10、MRR、nDCG、多跳证据集完整召回率 |
| 答案 | EM/F1 或领域适合指标、人工正确性、不可回答拒答率 |
| 证据 | citation precision、faithfulness、无依据陈述率 |
| 成本 | API calls、tokens、Tree 分支采样数、rerank/NLI calls、p50/p95、单题成本 |
| 稳定性 | API 错误率、JSON 失败率、Tree 无 terminal/无效答案率 |

对照组使用同一索引、同一模型和相同样本：

1. 当前 standard / router_hybrid。
2. 全部问题直接回答。
3. 全部问题单轮 BM25-RAG。
4. 三路由但 Tree 换成普通 CoT。
5. 完整三路由 Tree-MCTS。
6. 可选：DMQR on/off、dense/BM25、topN 和 Tree 参数敏感性。

采用配对 bootstrap 和 McNemar；Tree 使用至少 3 个 seed 报告运行方差。验收以领域基线为准，不追求原 Wikipedia 实验数值。

## 9. 实施顺序与门禁

### P0：领域契约和测试资产

- 明确领域答案格式、引用规则、topN、prompt profile、3-shot 示例库。
- 建五维验证集、路由 32 组合测试、领域 QA/证据测试集。
- 固化 Tree 参数表和 API capability 检查结果。

**门禁**：领域专家确认示例和测试集；五维标签无测试集泄漏。

### P1：API 与领域 BM25 基础设施

- 实现 API LanguageModel 适配、usage/trace、限流重试。
- 在 IndexService 中构建和版本化 BM25 资产，实现 Scope 过滤和 Evidence 映射。
- 接入真实排序的 CrossEncoder 与双向蕴含服务。

**门禁**：检索 Recall@10 达到领域设定底线；API n-sample/logprob fallback 测试通过；权限隔离无回归。

### P2：五维路由 + Simple/BM25 分支

- 完成 ICL、JSON 校验、固定路由、领域 demo、去噪生成、答案抽取。
- 以复合 stage 接入，但不启用 Tree 流量。

**门禁**：32 组合 100% 通过；Simple 零检索；BM25 只有一次答案生成；citation 映射正确。

### P3：Tree-MCTS 分支

- 适配 WorldModel/SearchConfig/MCTS-SE，接入 API、重排和 NLI。
- 添加每节点 trace：actions/clusters/logprob/r_useful/confidence/reward/Q/terminal。
- 设置单请求 API 调用和 wall-time 上限；失败不降级改变路由。

**门禁**：使用 stub API 的逐步算法轨迹测试通过；真实 API 上动作、置信度、终止和成本均符合参数约束。

### P4：领域配对评估与灰度

- 跑全部对照组、错误分析和成本报告。
- 先评测账号，再指定 KB 小流量；默认工作流不变。
- 只有答案质量、证据、延迟和成本均达标才扩大流量。

**建议上线门槛**：完整方法相对“全部 BM25-RAG”在目标多跳切片显著提升，同时 Simple 错误率不升高；Tree p95 和单题成本有明确预算；无静默降级和权限问题。

## 10. 完成定义

- [x] 三路由与全部 32 种维度组合一致。
- [x] Simple 不检索，BM25 单次去噪生成，Tree 不经过第二次通用生成。
- [x] Tree 的状态、动作聚类、6 次置信度采样、奖励、2 次 MCTS、3 层终止均真实执行。
- [x] 检索来自当前领域激活索引，重排真实排序，权限过滤有效。
- [x] API 不支持的能力有显式记录，并使用原算法已有 fallback，而非暗改公式。
- [ ] 领域测试集上完成配对质量、证据、成本和稳定性评估。
- [x] 现有标准/路由工作流及测试不回归。

代码与自动化门禁已实施；唯一未勾选项目需要真实 API、人工标注领域测试集及正式对照运行，不能由 stub/样例 JSON 验证替代。
