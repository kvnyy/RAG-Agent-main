# 扩展开发指南

## 新增 RAG 阶段

阶段实现两个字段和一个方法：

```python
class MyRetrievalStage:
    name = "retrieval.my_method"
    contract_version = "1.0"

    def execute(self, state, config):
        # 读取 state.request / state.evidence
        # 写入新的 evidence、trace 或 answer
        return state
```

注册方式：

1. 在 `bootstrap/container.py` 中注册内置阶段。
2. 或发布独立 Python 包，提供 `rag_platform.stages` entry point。
3. 在 WorkflowProfile 的 `stages` 列表中引用阶段名。

发布独立包时声明：

```toml
[project.entry-points."rag_platform.stages"]
my_method = "my_package.stages:MyRetrievalStage"
```

插件加载失败不会拖垮整个服务，会记录日志并跳过。

## 工作流示例

```json
{
  "workflow_name": "custom_v1",
  "stages": [
    {"type": "query.rewrite", "config": {}},
    {"type": "query.adaptive_classifier", "config": {"multi_hop_trigger_count": 3}},
    {
      "type": "retrieval.adaptive",
      "config": {
        "direct_answer_enabled": true,
        "standard": {"candidate_k": 30},
        "multi_hop": {
          "candidate_k": 20,
          "max_depth": 3,
          "branch": 3,
          "max_retrieval_calls": 12,
          "strategy": "mcts",
          "mcts_iterations": 2,
          "exploration_weight": 0.8,
          "early_stop_threshold": 0.55,
          "early_stop_patience": 2
        }
      }
    },
    {"type": "ranking.rerank", "config": {"top_k": 8}},
    {"type": "context.assemble", "config": {"max_context_tokens": 6000}},
    {"type": "generation.answer", "config": {"max_tokens": 1000}},
    {"type": "validation.citation", "config": {}}
  ]
}
```

激活后，新问答运行使用该配置；历史运行仍保留原快照。

## 新增领域包

目录约定：

```text
backend/app/plugins/my_domain/
├── manifest.yaml
├── prompts.py
├── rules.py
└── pack.py
```

清单至少声明：

```yaml
name: my_domain
version: 1.0.0
contract_version: "1.0"
description: 领域能力说明
capabilities:
  - domain.my_capability
workflows:
  - standard_v1
```

领域包可以注册工具、Prompt、规则、评测集和工作流，但不得进入 `domain` 或 `application`
公共层。核心平台不包含任何具体业务域的业务词，领域逻辑只允许出现在 `plugins/` 下。

## 替换模型或向量库

- 聊天模型：实现 `ChatModelPort` 与 `ChatModelResolverPort`，或在 ModelProfile 中切换
  OpenAI-compatible 配置。
- Embedding/Reranker：实现对应 Port，再在容器工厂中选择。
- 向量库：实现 `VectorIndexPort` 的 `ensure_ready`、`upsert`、`delete_index`、`search`
  和 `health`。
- 对象存储：实现 `ObjectStoragePort` 的 `put/get/delete/ping`。

适配器变更应配有契约测试，不应修改领域对象和工作流 Schema。
