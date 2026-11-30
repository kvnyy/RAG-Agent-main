import { Tag, Typography } from "antd";

export interface WorkflowStage {
  type: string;
  config?: Record<string, unknown>;
}

interface StageInfo {
  label: string;
  group: string;
  summary: string;
  input: string;
  output: string;
  details: string[];
}

const stageInfo: Record<string, StageInfo> = {
  "query.rewrite": {
    label: "查询改写",
    group: "理解问题",
    summary: "把依赖上一轮的追问补全为可独立检索的问题；没有指代或会话历史时保留原问题。",
    input: "当前问题、最近两轮会话",
    output: "改写后的查询",
    details: ["只处理“它、这个、上述、继续”等追问指代，不调用检索或答案生成。"],
  },
  "query.classifier": {
    label: "规则式问题分类",
    group: "判断意图",
    summary: "使用比较、多步、总结和精确查找等关键词识别问题类型，为后续处理提供分类标签。",
    input: "用户原始问题",
    output: "comparison / multi_hop / summarization 等类型",
    details: ["这是确定性关键词规则，不会调用大模型。"],
  },
  "query.adaptive_classifier": {
    label: "规则式三路分类",
    group: "选择路由",
    summary: "根据关键词和复杂度信号，将问题分为直接回答、单跳检索或多跳检索。",
    input: "改写后的查询",
    output: "direct / single_hop / multi_hop",
    details: ["这是现有 router_hybrid 工作流的规则分类器，不是 AdaptiveRAG 的五维 API 预测器。"],
  },
  "retrieval.hybrid": {
    label: "混合检索",
    group: "召回证据",
    summary: "在当前知识库和文档范围内执行稠密向量与稀疏词项召回，再融合为候选证据列表。",
    input: "改写后的查询、RunScope",
    output: "按融合得分排序的候选证据",
    details: ["candidate_k 决定进入后续重排的候选数量，权限和文档版本过滤在检索时生效。"],
  },
  "retrieval.adaptive": {
    label: "自适应检索（含多跳）",
    group: "召回证据",
    summary: "直接路由跳过检索；单跳执行一次召回；多跳在深度、分支和调用预算内继续补充证据。",
    input: "路由标签、查询、RunScope",
    output: "单轮或多轮检索证据",
    details: ["多跳策略可选 MCTS 或最佳优先搜索，最大深度和检索调用数用于限制成本。"],
  },
  "retrieval.tree_search": {
    label: "MCTS 证据树检索",
    group: "扩展证据",
    summary: "围绕子查询构建证据搜索树，在既定迭代与深度预算内选择更有价值的检索路径。",
    input: "复杂查询、候选文档、搜索参数",
    output: "搜索路径上的证据集合",
    details: ["这是独立的证据检索阶段，不会直接生成最终答案。"],
  },
  "ranking.rerank": {
    label: "证据重排",
    group: "筛选证据",
    summary: "使用查询与证据内容重新计算相关性得分，按分数排序并保留 top_k 条结果。",
    input: "候选证据、当前查询",
    output: "重排后的高相关证据",
    details: ["重排会改变证据顺序和得分，但不会生成新的文档内容。"],
  },
  "context.assemble": {
    label: "上下文装配",
    group: "组织提示词",
    summary: "过滤低分证据，将保留内容按引用编号拼入模型上下文，并同步建立引用元数据。",
    input: "重排证据、上下文预算",
    output: "带编号的参考内容与引用列表",
    details: ["最低证据分、相对分数比例和最大引用数共同决定最终进入模型的材料。"],
  },
  "generation.answer": {
    label: "答案生成",
    group: "生成答案",
    summary: "把用户问题、系统约束和装配后的参考内容发送给聊天模型，流式生成带引用的回答。",
    input: "原始问题、参考上下文、模型配置",
    output: "最终自然语言答案",
    details: ["直接路由使用无上下文提示词；非直接路由没有足够证据时返回明确拒答。"],
  },
  "validation.citation": {
    label: "引用校验",
    group: "结果校验",
    summary: "检查答案是否包含引用编号；有证据但答案未标注时，补充已有证据的引用标记。",
    input: "生成答案、引用列表",
    output: "带引用标记的最终答案",
    details: ["这一阶段只做引用格式处理，不会再次调用模型改写给定答案。"],
  },
  "workflow.adaptive_rag": {
    label: "AdaptiveRAG 自适应执行器",
    group: "完整复合流程",
    summary: "在一个复合阶段内完成五维分析、固定三路由、分支检索与生成，并直接返回答案和引用。",
    input: "用户问题、RunScope、领域示例与模型配置",
    output: "路由标签、答案、证据引用、Tree 轨迹与 API 用量",
    details: [
      "先用 API 预测 commonsense、temporal、specificity、precision、ambiguity 五个 low/high 维度。",
      "Simple 不检索；单跳经过多策略改写、纯稠密召回、chunk 去重和 dense score 阈值筛选后去噪生成；Tree 在稠密候选文档上执行 MCTS-SE。",
      "新链路不调用稀疏向量、BM25 或 RRF；BM25-Retrieval 仅保留为原实验路由标签。",
      "复合阶段直接产出答案，不会再串联通用生成阶段造成二次回答。",
    ],
  },
};

export const workflowStageOptions = Object.entries(stageInfo).map(([value, info]) => ({
  value,
  label: info.label,
}));

const parameterLabels: Record<string, string> = {
  candidate_k: "候选召回数",
  top_k: "重排保留数",
  retrieval_count: "阈值筛选后保留文档数",
  top_k_per_query: "每个改写查询召回数",
  tree_candidate_k: "Tree 稠密候选文档数",
  reranker_model: "Tree CrossEncoder 模型",
  max_context_tokens: "上下文 Token 预算",
  max_tokens: "最大生成 Token",
  minimum_evidence_score: "最低证据分",
  minimum_dense_score: "单跳最低稠密相似度",
  relative_score_ratio: "相对最高分比例",
  max_citations: "最大引用数",
  multi_hop_trigger_count: "多跳高维阈值",
  direct_answer_enabled: "允许直接回答",
  max_depth: "最大搜索深度",
  branch: "搜索分支数",
  max_retrieval_calls: "最大检索调用数",
  strategy: "多跳搜索策略",
  mcts_iterations: "MCTS 迭代次数",
  exploration_weight: "PUCT 探索权重",
  early_stop_patience: "早停等待轮数",
  early_stop_threshold: "早停阈值",
  api_logprobs: "请求 API logprobs",
  num_shots: "五维 ICL 示例数",
  seed: "随机种子",
  max_retries: "最大重试次数",
  n_confidence: "答案置信采样数",
  batch_size: "采样批大小",
  temperature: "采样温度",
  early_stop_base: "置信早停批次",
  n_actions: "每步动作数",
  depth_limit: "Tree 深度上限",
  reward_alpha: "有用性奖励权重",
  reward_confidence_default: "默认可置信奖励",
  n_iters: "MCTS 迭代数",
  w_exp: "PUCT 探索权重",
  domain_postfix: "领域附加指令",
  system_prompt: "系统提示词",
};

export function WorkflowGuide({
  stages,
  compact = false,
}: {
  stages: WorkflowStage[];
  compact?: boolean;
}) {
  if (!stages.length) return null;
  return (
    <div className={`workflow-guide${compact ? " is-compact" : ""}`}>
      <div className="workflow-guide-heading">
        <div>
          <Typography.Text strong>按执行顺序理解工作流</Typography.Text>
          <Typography.Text type="secondary">共 {stages.length} 个阶段</Typography.Text>
        </div>
        <span>用户问题 → 证据处理 → 答案与引用</span>
      </div>
      <div className="workflow-step-list">
        {stages.map((stage, index) => (
          <WorkflowStep
            key={`${stage.type}-${index}`}
            stage={stage}
            index={index}
            isLast={index === stages.length - 1}
            compact={compact}
          />
        ))}
      </div>
    </div>
  );
}

function WorkflowStep({
  stage,
  index,
  isLast,
  compact,
}: {
  stage: WorkflowStage;
  index: number;
  isLast: boolean;
  compact: boolean;
}) {
  const info = stageInfo[stage.type] ?? {
    label: stage.type,
    group: "自定义阶段",
    summary: "执行插件注册表中的自定义处理逻辑。",
    input: "上一阶段的状态",
    output: "传递给下一阶段的状态",
    details: [],
  };
  const parameters = flattenConfig(stage.config ?? {});
  return (
    <section className="workflow-step">
      <div className="workflow-step-rail">
        <span>{String(index + 1).padStart(2, "0")}</span>
        {!isLast && <i />}
      </div>
      <div className="workflow-step-content">
        <div className="workflow-step-title">
          <div>
            <Tag bordered={false}>{info.group}</Tag>
            <Typography.Title level={5}>{info.label}</Typography.Title>
          </div>
          <Typography.Text code>{stage.type}</Typography.Text>
        </div>
        <p className="workflow-step-summary">{info.summary}</p>
        <div className="workflow-step-io">
          <div><span>输入</span><strong>{info.input}</strong></div>
          <div><span>输出</span><strong>{info.output}</strong></div>
        </div>
        {!compact && info.details.length > 0 && (
          <ul className="workflow-step-notes">
            {info.details.map((detail) => <li key={detail}>{detail}</li>)}
          </ul>
        )}
        {stage.type === "workflow.adaptive_rag" && <AdaptiveRouteGuide />}
        {!compact && parameters.length > 0 && (
          <div className="workflow-parameters">
            <span className="workflow-parameters-title">本阶段实际参数</span>
            <dl>
              {parameters.map(([key, value]) => (
                <div key={key}>
                  <dt title={key}>{parameterLabels[key.split(".").at(-1) ?? key] ?? key}</dt>
                  <dd>{formatParameter(value)}</dd>
                </div>
              ))}
            </dl>
          </div>
        )}
      </div>
    </section>
  );
}

function AdaptiveRouteGuide() {
  const routes = [
    {
      name: "1 · Simple",
      rule: "commonsense = high 且 ambiguity = low",
      action: "不检索，直接调用一次模型生成答案。",
    },
    {
      name: "2 · Tree-Retrieval（MCTS-SE）",
      rule: "temporal / specificity / precision / ambiguity 中至少 3 个为 high",
      action: "从纯稠密候选文档进行子问题分解、双向蕴含聚类、MCTS-SE 搜索，深度到限时强制输出 overall answer。",
    },
    {
      name: "3 · 单跳稠密检索",
      rule: "实验兼容标签 BM25-Retrieval；其余全部情况（包括四维中只有 1～2 个 high）",
      action: "多策略查询改写 → 纯稠密召回 → chunk 去重 → dense score 排序与阈值筛选 → 去噪 Prompt → 单次生成并抽取答案。",
    },
  ];
  return (
    <div className="adaptive-route-guide">
      <strong>路由判断顺序不可变</strong>
      {routes.map((route) => (
        <div className="adaptive-route" key={route.name}>
          <Tag color={route.name.includes("Simple") ? "green" : route.name.includes("Tree") ? "purple" : "cyan"}>
            {route.name}
          </Tag>
          <div><strong>{route.rule}</strong><span>{route.action}</span></div>
        </div>
      ))}
    </div>
  );
}

function flattenConfig(config: Record<string, unknown>, prefix = ""): Array<[string, unknown]> {
  return Object.entries(config).flatMap(([key, value]) => {
    const path = prefix ? `${prefix}.${key}` : key;
    if (value && typeof value === "object" && !Array.isArray(value)) {
      const entries = Object.entries(value as Record<string, unknown>);
      return entries.length ? flattenConfig(value as Record<string, unknown>, path) : [[path, value]];
    }
    return [[path, value]];
  });
}

function formatParameter(value: unknown): string {
  if (typeof value === "boolean") return value ? "开启" : "关闭";
  if (Array.isArray(value)) return value.length ? `${value.length} 项` : "未配置";
  if (value === null || value === undefined || value === "") return "未配置";
  if (typeof value === "object") return JSON.stringify(value);
  return String(value);
}
