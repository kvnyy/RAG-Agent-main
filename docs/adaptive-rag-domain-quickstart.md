# AdaptiveRAG 垂直领域工作流运行说明

核心实现位于 `backend/app/adaptive_rag/`。`backend/app/plugins/InstructRAG/src/` 仅保留原始研究代码，不再承载线上实现。

## 已实现

- `workflow.adaptive_rag`：五维预测、固定三路由、Simple/单跳纯稠密/Tree 生成和引用映射。
- `DomainDenseRetriever`：多策略查询改写、逐查询稠密召回、chunk 去重和来源轨迹；不调用稀疏索引或 RRF。
- `TransformerCrossEncoder`：仅用于 Tree 节点 Top-3 重排和最终引用筛选；单跳不再调用重排器。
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
EMBEDDING_BACKEND=openai
EMBEDDING_BASE_URL=https://your-embedding-endpoint/v1
EMBEDDING_MODEL=qwen3-embedding:0.6b
EMBEDDING_DIMENSIONS=1024
EMBEDDING_API_KEY=your-embedding-key
```

单跳直接按 dense score 排序和过滤，不需要 CrossEncoder。Tree 仍必须使用 CrossEncoder，未配置时会明确失败；只有离线测试可以显式设置 `allow_lexical_fallback=true`：

```dotenv
ADAPTIVE_RAG_RERANKER_MODEL=/path/to/bge-reranker-large
ADAPTIVE_RAG_RERANKER_DEVICE=cpu
# 需要可选依赖 torch + transformers
```

在当前 `adaptive-rag` 环境中可安装：

```powershell
D:\env-manage\anaconda3\envs\adaptive-rag\python.exe -m pip install -r backend\requirements-adaptive-rag.txt
```

### 本机已验证的 OpenAI 兼容 Embedding

可以使用 Ollama 提供 Qwen3-Embedding-0.6B，无需把 DeepSeek 聊天端点误用作 Embedding：

```powershell
ollama pull qwen3-embedding:0.6b
# 如果 11434 端口没有服务，单独运行：ollama serve
```

索引配置为 `embedding_backend=openai`、`embedding_base_url=http://127.0.0.1:11434/v1`、`embedding_model=qwen3-embedding:0.6b`、`embedding_dimensions=1024`，本地 API Key 可设为 `ollama`。该模型在本机已实测返回 1024 维向量；更换 Embedding 后必须新建并激活索引版本。

旧版 BGE-M3 可继续使用 `embedding_model=bge-m3` 和 1024 维作为回滚方案。回滚时重新激活原 BGE-M3 索引版本及对应索引配置，不能将 Qwen3 和 BGE-M3 的向量混在同一索引中。

## 索引

索引只执行“文档解析 → 文本切分 → Embedding → 向量库”。新上传文档后正常调用 `POST /api/v1/knowledge-bases/{kb_id}/index-builds`。

索引配置保存于 index profile，构建和查询都使用该索引版本绑定的 Embedding。推荐 `chunk_size=300`、`chunk_overlap=50`、`qwen3-embedding:0.6b`、1024 维。修改切分参数后需要基于原文重新解析/切分文档，再构建并激活新索引；只重建向量不会修改旧 chunk。

`BM25-Retrieval` 仅作为原实验路由标签保留，实际单跳执行纯稠密检索。历史标准工作流使用的 BM25/RRF 资产与新 AdaptiveRAG 执行链无关。

## 工作流配置示例

可通过配置接口复制 `adaptive_rag_domain_v1` 并设置领域示例。核心结构：

```json
{
  "workflow_name": "adaptive_rag_domain_legal",
  "stages": [{
    "type": "workflow.adaptive_rag",
    "config": {
      "top_k_per_query": 10,
      "tree_candidate_k": 40,
      "retrieval_count": 8,
      "minimum_dense_score": 0.6,
      "minimum_evidence_score": 0.6,
      "max_citations": 6,
      "reranker_model": "BAAI/bge-reranker-large",
      "max_tokens": 1024,
      "dimensions": {
        "num_shots": 3,
        "seed": 42,
        "max_retries": 2,
        "examples": [{
          "question": "Session.send 的默认超时时间是多少？",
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

stage trace 包含：维度预测、原始路由、改写策略和查询、候选文档数、单跳 dense score 阈值、Tree 重排与每一步动作/聚类/采样/置信度/reward/terminal path、API 调用与 token usage。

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

自动化测试覆盖全部 32 种路由组合、Simple 零检索、多查询稠密召回与 chunk 去重、首个 demo、单跳 dense score 低分过滤且不调用重排器、Tree 禁止词法重排静默降级、Tree 组内动作采样、6 次置信度采样、深度强制终止、MCTS 迭代、索引构建、引用、Scope 过滤和评估 CLI。

这些测试属于方法与平台回归门禁，不替代真实领域验收。正式质量结论仍需配置真实 API 与交叉编码器，并在独立、人工标注的领域测试集上运行对照组；未提供这些资源时不得声称已完成真实数据质量提升验证。
