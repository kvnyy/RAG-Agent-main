# Standard / Adaptive Workflow 契约

## 1. 共同输入

Workflow 接收授权后的 QueryContext、不可变 Workflow/Retrieval/Model/Prompt 快照、PipelineBuilder 构造的组件以及事件/取消上下文。Workflow 不读取全局 Container、环境变量或具体存储客户端。

## 2. Standard Workflow

默认顺序：

```text
RetrievalPipeline
（内部包含 PreProcessor + Retriever + PostProcessor）
-> GenerationPipeline
（内部包含 Context/Prompt/Generator/Parser + CitationValidator）
```

`standard_v1` 的公开行为、事件和配置别名保持兼容；内部可由细粒度组件适配旧 RagStage。

## 3. Adaptive Workflow

```text
五维 DimensionPredictor
-> apply_rules
   -> Simple/direct: GenerationPipeline（EvidenceSet 为空）
   -> BM25-Retrieval/single-hop: 一次 RetrievalPipeline + GenerationPipeline
   -> Tree-Retrieval/multi-hop: 多轮 Retrieval/PostProcessing + GenerationPipeline
```

- Adaptive 只增加分类、路由、树搜索和多轮预算控制。
- 单跳、多跳共用 Retriever/PostProcessor/Generator 端口及 Scope 解析。
- `BM25-Retrieval` 是历史路由标签，其实际检索器由配置和 Trace 明确，不能凭名称假定使用 BM25。
- Tree 每轮保存检索路径和证据 Provenance，最终返回实际用于生成的证据 ID 集合。

## 4. 运行时与注册表

- Application 依赖 `WorkflowRuntime` / `WorkflowCatalog` 抽象。
- WorkflowRuntime 通过 PipelineBuilder 获取组件，不让 ChatService 直接依赖具体 PluginRegistry。
- 旧 `RagStage` 和 `workflow.adaptive_rag` 可通过适配器注册；新组件使用细粒度端口。
- 复合 Workflow 声明提供 retrieval/ranking/context/generation/validation 能力，但内部仍遵守对应组件契约。

## 5. 配置与可复现性

- Workflow、组件和模型配置均有 Schema 版本及配置哈希。
- 保存默认值解析后的实际快照，不只保存 Profile ID。
- 未知关键字段、契约不兼容、缺失必需能力必须在校验阶段失败。
- 降级检索器、重排器、模型或 MetadataExtractor 必须显式记录。

## 6. 非目标

不引入通用 DAG 引擎，不强制 Standard 迁移为 Adaptive，不以 LangGraph 替换现有运行时。只有已记录需求无法由两种明确编排满足时，才另立 ADR。

## 7. 验证

- Standard 使用同一组件 Fake 的兼容性测试。
- 全部 Adaptive 路由组合、direct 零检索/零引用、单跳和多跳预算测试。
- 两种 Workflow 的 Scope、证据、模型和 Citation 契约一致。
- Tree 的 `used_evidence_ids` 来自树路径实际使用证据。

