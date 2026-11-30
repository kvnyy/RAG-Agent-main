# AdaptiveRAG 垂直领域实施设计：五维路由、纯稠密检索与 MCTS-SE

> 本文是当前实施基线。早期“领域 BM25 + 可选 DMQR”的方案已废弃。新 AdaptiveRAG 执行链不使用稀疏向量、BM25、双路召回或 RRF。

## 1. 目标与边界

目标不是复现 Wikipedia 实验数值，而是把方法接入当前平台：聊天与五维预测通过 OpenAI 兼容 API，垂直领域文档自行切分并构建稠密向量索引，单跳与多跳共享同一套文档版本和权限范围。

- 保留 `Simple / BM25-Retrieval / Tree-Retrieval` 三个原始路由标签，便于实验轨迹和评估数据兼容。
- `BM25-Retrieval` 只是标签，实际执行“多策略改写 + 纯稠密召回 + dense score 筛选”。
- 旧 `standard_v1 / router_hybrid_v1` 可继续服务历史配置，但不属于新 AdaptiveRAG 执行链。
- 单跳不调用重排器；Tree 不允许静默退回词法重排。只有离线测试显式设置 `allow_lexical_fallback=true` 才能使用测试替身。

## 2. 索引阶段

```text
文档解析 -> 文本切分 -> OpenAI 兼容 Embedding -> 稠密向量库
```

推荐垂直领域起点：

| 配置 | 值 |
|---|---|
| parser | auto |
| chunk_size | 300 |
| chunk_overlap | 50 |
| embedding_backend | openai |
| embedding_model | BAAI/bge-m3（以服务方实际模型名为准） |
| embedding_dimensions | 1024 |

索引配置绑定到 index profile，索引版本保存 profile ID 和快照。构建与查询必须通过同一索引版本解析 Embedding，禁止查询时悄悄使用启动默认模型。API 返回维度与配置不一致时构建失败。

修改 `chunk_size/chunk_overlap` 后必须根据原文重新解析、切分并构建新索引。只对旧 chunk 重建向量不会完成 300/50 重切分。

## 3. 五维预测与固定路由

`DimensionPredictor` 使用 API 预测 `commonsense / temporal / specificity / precision / ambiguity`，每个维度只能是 `low` 或 `high`。`apply_rules()` 顺序不可变：

```text
if commonsense == high and ambiguity == low:
    Simple
elif count_high(temporal, specificity, precision, ambiguity) >= 3:
    Tree-Retrieval
else:
    BM25-Retrieval  # 兼容标签，实际为单跳纯稠密路径
```

Simple 优先级最高，`ambiguity` 参与 Tree 的 high 计数。JSON 解析失败会记录重试轨迹，最终回退为全 low，不根据 rationale 文本反推路由。

## 4. 检索与生成阶段

### 4.1 Simple

```text
问题及五维特征 -> 规则路由 -> 无检索上下文 Prompt -> LLM -> retrieve_answer()
```

- 不执行查询改写、向量检索或重排。
- 不把文档或 BM25 分支 demo 放入 Prompt。
- 单次生成，`temperature=0`，默认 `max_tokens=1024`。
- 优先抽取 `The answer is ...`，抽取失败回退完整生成文本。

### 4.2 单跳：稠密检索与去噪生成

```text
问题
 -> 多策略查询改写
 -> 每个查询执行稠密向量召回
 -> 按 chunk 合并去重并保留来源查询
 -> 按 dense score 排序
 -> 最低稠密相似度过滤与 Top-K
 -> 去噪指令 + 第一个领域 demo + 文档 + 问题
 -> LLM 单次生成
 -> retrieve_answer()
```

改写策略来自原 `multihop_retrieve.py`：

1. `GeneralSearchRewriting`
2. `KeywordRewriting`
3. `PseudoAnswerRewriting`
4. `CoreContentExtraction`

模型按问题选择其中若干策略；空输出或无法解析时明确记录 fallback，并至少使用原问题执行一次稠密查询。

默认参数：

| 参数 | 默认值 | 含义 |
|---|---:|---|
| top_k_per_query | 10 | 每条改写查询的稠密候选数 |
| retrieval_count | 8 | dense score 阈值过滤后最多保留的文档数 |
| max_citations | 6 | 进入 Prompt 和引用列表的最大文档数 |
| minimum_dense_score | 0.6 | 低于该稠密相似度的 chunk 不进入单跳 Prompt/引用 |

dense score 是向量检索的相似度，不是 CrossEncoder 概率。`0.6` 是垂直领域的工程初始值，正式质量结论仍需用独立标注集校准，不能与 Tree 的 `minimum_evidence_score` 混用。去噪不是额外的词法过滤器，而是 Prompt 指令和少样本示例：文档有用时说明依据，无用时忽略文档并依靠模型知识，且不得伪造文档支持。

### 4.3 多跳：Tree-Retrieval / MCTS-SE

```text
原问题 -> 稠密候选文档（默认 40）
 -> 生成候选子问题
 -> 双向语义蕴含聚类
 -> MCTS 选择、扩展、模拟、回溯
 -> 当前子问题重排 Top-3 文档
 -> 多次子答案采样与一致度置信估计
 -> 迭代扩展推理链
 -> 汇总原始问题
 -> retrieve_answer()
```

| 组件 | 固定值 |
|---|---|
| WorldModel | n_confidence=6, batch_size=2, temperature=0.6, early_stop_base=2, early_stop_threshold=0.5 |
| SearchConfig | n_actions=3, batch_size=1, temperature=0.5, reward_alpha=0.5, reward_confidence_default=0.6 |
| 深度 | depth_limit=3，到限强制 overall answer |
| MCTS | n_iters=2, w_exp=0.8, cum_reward=np.mean, calc_q=max |
| 聚合 | edge-weight-group-length，retrieve_answer 抽取 |

Tree 候选也是纯稠密召回，不经过稀疏检索或 RRF。没有候选文档时明确返回候选不足，不伪造推理链。

## 5. 代码映射

```text
backend/app/adaptive_rag/
  dimensions.py          五维 API 预测与解析
  routing.py             固定三路由和兼容标签
  rewrite.py             四策略查询改写
  retrieval.py           纯稠密 Scope 检索、BGE CrossEncoder、蕴含判断
  prompting.py           Simple、单跳去噪、Tree Prompt 与答案抽取
  tree.py                子问题聚类、MCTS-SE、置信度与奖励
  executor.py            三分支编排，禁止额外通用二次生成
  evaluation.py          领域答案、路由、证据、延迟和成本评估

backend/app/infrastructure/
  container.py           按 profile 解析 Embedding 与 CrossEncoder
  embeddings.py          OpenAI 兼容 Embedding 和维度校验
  vector.py              search_dense()，新链不调用 search()/RRF
```

`backend/app/plugins/InstructRAG/src/` 仅保留研究参考，不是线上运行入口。

## 6. 配置与上线顺序

1. 配置真实聊天模型，确认五维预测能稳定输出 JSON。
2. 配置独立的 Embedding `base_url / API Key / model / dimensions`，不能默认聊天端点一定支持 Embedding。
3. 为 Tree 配置 `BAAI/bge-reranker-large` 或确认的等价 CrossEncoder，安装 `torch + transformers`；单跳无此依赖。
4. 按 300/50 从原文重新切分目标文档，构建并激活新向量索引。
5. 配置检索参数和领域 ICL/demo，激活 `adaptive_rag_domain_v1` 的派生版本。
6. 先在独立人工标注集评估，再替换当前业务工作流。

真实模型、Embedding 服务或重排依赖未就绪时，不得把配置保存成功表述为真实链路验证成功。

## 7. 评估与门禁

至少保留以下对照：

- 全部 Simple 直接回答。
- 全部单跳纯稠密 RAG。
- 五维路由 AdaptiveRAG。
- 多跳切片上比较单跳与 Tree，记录 API 次数、p50/p95 延迟和失败率。

指标包括答案 EM/F1 或人工正确率、五维/路由准确率、证据 Recall@K、检索率、引用正确性、错误率和成本。路由与 Tree 参数必须固化到 run snapshot。

自动化门禁：

```powershell
python -m pytest tests/platform -q
python -m ruff check backend/app tests/platform --config backend/pyproject.toml
lint-imports backend/pyproject.toml
cd frontend-react
pnpm build
```

重点回归：32 种维度组合、Simple 零检索、多查询 chunk 去重、单跳低 dense score 证据不进入 Prompt 且不调用重排器、Tree 未配置 CrossEncoder 明确失败、`search_dense()` 不调用稀疏/RRF、Tree 保持 MCTS-SE、Embedding 构建与查询配置一致。
