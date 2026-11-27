# AdaptiveRAG 垂直领域工作流运行说明

核心实现位于 `backend/app/adaptive_rag/`。`backend/app/plugins/InstructRAG/src/` 仅保留原始研究代码，不再承载线上实现。

## 已实现

- `workflow.adaptive_rag`：五维预测、固定三路由、Simple/BM25/Tree 生成和引用映射。
- `PersistentBm25Index`：索引版本化 BM25/Okapi 倒排资产，新建索引版本时自动构建并持久化。
- `ApiLanguageModel`：OpenAI 兼容 API 的多次采样、token usage 和 logprobs fallback。
- Tree-MCTS：子问题、动作蕴含聚类、6 次答案采样、置信度、有用性奖励、2 次 MCTS、3 层终止。
- `adaptive_rag_domain_v1`：已注册但默认停用；旧工作流保持原行为。

重命名后的 stage ID 为 `workflow.adaptive_rag`，环境变量前缀为 `ADAPTIVE_RAG_`。如果已经保存过旧名称的工作流配置，需要将 stage type 和 profile 名称同步更新后再激活。

## 配置

模型使用当前 ChatRun 快照中的 active model profile，支持 OpenAI/DeepSeek/OpenAI-compatible API。

```dotenv
CHAT_BACKEND=openai_compatible
CHAT_BASE_URL=https://your-endpoint/v1
CHAT_MODEL=your-model
CHAT_API_KEY=your-key
BM25_PERSIST_PATH=./data/domain_bm25.json
```

Tree 默认在开发环境使用 lexical reranker fallback。正式方法评估应配置交叉编码器：

```dotenv
ADAPTIVE_RAG_RERANKER_MODEL=/path/to/bge-reranker-large
ADAPTIVE_RAG_RERANKER_DEVICE=cpu
# 需要可选依赖 torch + transformers
```

## 索引

新上传文档后正常调用 `POST /api/v1/knowledge-bases/{kb_id}/index-builds`。BM25 与向量索引使用同一个 index version 和 document version scope。

**升级前已存在的索引没有 BM25 资产，必须重新构建索引版本。** 回滚会重新使用旧 index version 对应的 BM25 资产。

## 工作流配置示例

可通过配置接口复制 `adaptive_rag_domain_v1` 并设置领域示例。核心结构：

```json
{
  "workflow_name": "adaptive_rag_domain_legal",
  "stages": [{
    "type": "workflow.adaptive_rag",
    "config": {
      "retrieval_count": 10,
      "max_tokens": 1024,
      "dimensions": {
        "num_shots": 3,
        "seed": 42,
        "max_retries": 2,
        "examples": [{
          "question": "合同约定的押金返还期限是哪一天？",
          "dimensions": {
            "commonsense": "low",
            "temporal": "high",
            "specificity": "high",
            "precision": "high",
            "ambiguity": "low"
          }
        }]
      },
      "demos": [{
        "question": "设备保修多久？",
        "rationale": "文档规定标准保修期。The answer is 两年。",
        "documents": [{"title": "保修手册", "text": "标准保修期为两年"}]
      }],
      "domain_postfix": "答案必须使用中文；无法从材料确认时明确说明。",
      "tree": {
        "n_confidence": 6,
        "batch_size": 2,
        "temperature": 0.6,
        "early_stop_base": 2,
        "early_stop_threshold": 0.5,
        "n_actions": 3,
        "depth_limit": 3,
        "reward_alpha": 0.5,
        "reward_confidence_default": 0.6,
        "n_iters": 2,
        "w_exp": 0.8,
        "seed": 42
      }
    }
  }]
}
```

ICL examples 应来自独立训练/验证问题并经人工审核，不得来自最终测试集。线上只发送目标问题，不发送标准答案。

## 输出与观测

stage trace 包含：维度预测、原始路由、候选文档数、Tree 每一步动作/聚类/采样/置信度/reward/terminal path、API 调用与 token usage。

Tree 的答案由复合 stage 直接返回，不再进入 `generation.answer`。citation 是独立元数据，不通过额外生成追加。

## 领域评估

评估 JSON 字段支持：

- `prediction`、`answers`、`correct`（可选人工判定）、`error`。
- `retrieval_type`、`gold_route`、`predicted_dimensions`、`gold_dimensions`。
- `retrieved_chunk_ids`、`gold_chunk_ids`。
- `latency_sec`、`usage.api_calls`。

```powershell
python scripts/evaluate_adaptive_rag_domain.py results/adaptive_rag.json --out reports/adaptive_rag.json
python scripts/evaluate_adaptive_rag_domain.py results/adaptive_rag.json --compare-b results/bm25.json --bootstrap 2000
```

报告 EM/F1、五维/路由准确率、证据 Recall@10、检索率、错误率、延迟、API 调用数，以及配对 bootstrap CI 和 McNemar 检验。

## 实施验证

```powershell
python -m pytest tests/platform -q
python -m compileall -q backend/app scripts/evaluate_adaptive_rag_domain.py
```

自动化测试覆盖全部 32 种路由组合、Simple 零检索、BM25 首个 demo 与单次生成、Tree 组内动作采样、6 次置信度采样、深度强制终止、MCTS 迭代、索引构建、引用、Scope 过滤和评估 CLI。

这些测试属于方法与平台回归门禁，不替代真实领域验收。正式质量结论仍需配置真实 API 与交叉编码器，并在独立、人工标注的领域测试集上运行对照组；未提供这些资源时不得声称已完成真实数据质量提升验证。
