# 第一层实验：直接回答准入

## 目标

本实验只评估单轮分层路由的第一层：判断一个问题是否可以脱离当前工程证据直接回答。只输入当前问题，不接收对话历史或工程元信息。`direct_gold=true` 表示明确通用或题面自足，答案不依赖未提供的工程事实；`direct_gold=false` 表示需要工程证据，或不能确认可脱离工程回答。依赖公开最新事实的题不纳入主评测；模型遇到此类应判不确定，检索回退不保证工程资料能回答。

## 最小标注格式

| `qid` | `question` | `direct_gold` |
| --- | --- | --- |
| Q001 | 什么是状态机？ | `true` |
| Q002 | 本项目状态机包含哪些状态？ | `false` |
| Q003 | 看门狗超时时间是多少？ | `false` |

标注原则：判断正确答案是否会随工程实现、配置、版本、需求、协议实例或运行状态变化。没有明确工程术语但询问具体参数、当前行为或项目事实时，仍标为 `false`。含有通用知识和项目事实的混合问题整体标为 `false`。若无法判断是否独立于当前项目，也标为 `false`。

实际 JSONL 为每行一个对象：

```jsonl
{"qid":"Q001","question":"什么是状态机？","direct_gold":true}
{"qid":"Q002","question":"本项目状态机包含哪些状态？","direct_gold":false}
{"qid":"Q003","question":"看门狗超时时间是多少？","direct_gold":false}
```

建议按项目、模块或问题模板划分开发集和测试集，避免仅按随机行划分导致近重复问题泄漏。测试集在规则和提示词冻结后使用。

## 对比实验臂

| Arm | 判定方式 |
| --- | --- |
| `always_retrieve` | 所有问题进入检索，作为保守基线 |
| `llm_project_independence` | 本地模型输出 `DEPENDENT`、`UNCERTAIN`、`INDEPENDENT`，只有最高档放行 |
| `conservative_hybrid` | 明确查询特定项目/实例或本地文件事实时硬否决，否则使用同一分档；规则不会直接放行 |

`--arms all` 时，同一题的两个模型臂共享分类结果（包括失败），最多调用一次分类器。硬否决行不消费该分类结果，不记录档位或分数。

本实验只输出 direct/retrieve 决策，不访问语料正文、不构造 BM25 检索器、不执行检索，也不生成最终答案。模型调用失败或结构化输出无效时采取 fail-closed：预测检索，同时保留失败状态并计入失败统计。

## 运行

先创建最小 JSONL 文件，例如 `data/routing/direct-admission/test.jsonl`，再运行：

```bash
python -m experiments.cli admission \
  --dataset data/routing/direct-admission/test.jsonl \
  --output data/routing/direct-admission/run-01 \
  --arms all \
  --model qwen3:4b-instruct

python -m experiments.cli score-admission \
  --run data/routing/direct-admission/run-01 \
  --dataset data/routing/direct-admission/test.jsonl \
  --output data/routing/direct-admission/score-01
```

只运行 `--arms always_retrieve` 时可省略 `--model`。输出目录必须是一个尚不存在的新目录。

## 模型选型

本层任务是保守的三分类准入判断，不需要长文本生成或复杂链式推理。模型需要稳定遵循中文分类提示词，并可靠地产生 JSON Schema 约束的 `DEPENDENT`、`UNCERTAIN`、`INDEPENDENT` 结果。因此优先选择本地可运行的 instruct 模型，而不是默认开启较长思考过程的 reasoning/thinking 模型。

建议实验矩阵：

| 角色 | 推荐模型 | 用途 |
| --- | --- | --- |
| 主模型 | `qwen3:4b-instruct` | 中文指令遵循、运行成本和显存占用较均衡，作为当前默认候选 |
| 能力上限 | `qwen3:8b` 或同系列 8B instruct 变体 | 检查更大模型是否进一步降低应检未检率 |
| 跨家族基线 | `gemma3:4b` | 检查结论是否只对 Qwen 模型家族成立 |
| 开发期快速试验 | `qwen3:4b` | 已可本地运行，可用于调试流程，但默认 thinking 行为可能带来不必要延迟，不作为首选正式模型 |

模型选型不能只依据通用 benchmark。对本实验应在开发集上直接比较**应检未检率**、**通用题放行率**、结构化输出失败率和平均延迟；其中应检未检率优先级最高。测试集只在模型、提示词和规则冻结后用于最终报告，避免按测试结果反复换模型。

若主模型已安装，可按如下方式运行：

```bash
python -m experiments.cli admission \
  --dataset data/routing/direct-admission/test.jsonl \
  --output data/routing/direct-admission/run-01 \
  --arms all \
  --model qwen3:4b-instruct
```

实际模型名必须与 `ollama list` 中的本地 tag 完全一致。正式实验应记录 `config.json` 中的模型名、digest、Ollama 版本和推理参数，以保证不同运行之间可追溯。

## 指标与分母

主指标为：

- **应检未检率**：`FP / (FP + TN)`，即标注为不可直答的题中被放行的比例，包括工程事实题和无法确认项目无关的题。
- **通用题放行率**：`TP / (TP + FN)`，即标注为可直答的题中被放行的比例。

同时报告混淆计数、总放行率、放行风险 `FP / (TP + FP)`、门控失败率、各档数量、各否决规则命中数与实际分类调用数。分母为零时输出 `null`。`coverage.json` 的 `paired_veto` 列出硬否决拦下的错误放行和正确放行的题号及数量。模型故障仍纳入二元指标分母，不能把失败回退解释成分类成功。共享分类运行的逐臂耗时不等同于独立部署的延迟。

本协议标记为 `direct-admission-v2`。三档编码 `0 / 0.5 / 1` 不是概率，只放行最高档；开发集用于修订提示词和否决规则，不做连续阈值扫描，也不预设数值验收门槛。旧 v1 产物仅按原口径评分，不与 v2 混比。`retrieval_triggered` 只表示判定要求检索，不表示执行过检索。

## 实验边界

该实验验证的是直接回答准入决策，不验证来源选择、多跳判别、证据召回或最终答案质量。后续完整分层路由实验可复用同一批问题，但需要额外标注必要来源和检索深度；这些字段不属于本第一层实验的必需标注。
