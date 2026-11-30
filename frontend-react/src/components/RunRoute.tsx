import { PartitionOutlined } from "@ant-design/icons";
import { Tag, Timeline, Tooltip } from "antd";

export type RunStage = Record<string, unknown>;

type RouteKind = "simple" | "single" | "tree";

interface RoutePresentation {
  kind: RouteKind;
  raw: string;
  shortLabel: string;
  label: string;
  color: string;
  description: string;
}

const dimensionNames = ["commonsense", "temporal", "specificity", "precision", "ambiguity"];
const treeDimensionNames = ["temporal", "specificity", "precision", "ambiguity"];

const stageLabels: Record<string, string> = {
  "workflow.adaptive_rag": "AdaptiveRAG 五维路由与执行",
  "query.rewrite": "查询改写",
  "query.classifier": "问题分类",
  "query.adaptive_classifier": "规则式三路分类",
  "retrieval.hybrid": "混合检索",
  "retrieval.adaptive": "自适应检索",
  "retrieval.tree_search": "MCTS 证据树检索",
  "ranking.rerank": "证据重排",
  "context.assemble": "上下文装配",
  "generation.answer": "答案生成",
  "validation.citation": "引用校验",
};

function routePresentation(stage: RunStage): RoutePresentation | null {
  const raw = String(stage.route ?? "");
  if (raw === "Simple" || raw === "direct") {
    return {
      kind: "simple",
      raw,
      shortLabel: raw === "Simple" ? "Simple · 无检索" : "Direct · 无检索",
      label: raw === "Simple" ? "Simple · 直接生成答案" : "直接回答 · 无检索",
      color: "green",
      description: raw === "Simple"
        ? "问题及五维特征 → 规则路由器 → 无检索上下文 Prompt → LLM 直接回答。"
        : "当前工作流跳过检索，使用无上下文 Prompt 直接生成答案。",
    };
  }
  if (raw === "Tree-Retrieval" || raw === "multi_hop") {
    return {
      kind: "tree",
      raw,
      shortLabel: raw === "Tree-Retrieval" ? "Tree · MCTS-SE" : "多跳检索",
      label: raw === "Tree-Retrieval" ? "Tree-Retrieval · 多跳树搜索" : "多跳检索",
      color: "purple",
      description: raw === "Tree-Retrieval"
        ? "候选文档 → 子问题聚类 → MCTS-SE → 节点 Top-3 重排 → 迭代推理并汇总答案。"
        : "在配置深度、分支和检索调用预算内扩展证据，再生成最终答案。",
    };
  }
  if (raw === "BM25-Retrieval" || raw === "single_hop") {
    return {
      kind: "single",
      raw,
      shortLabel: raw === "BM25-Retrieval" ? "单跳 · 稠密检索" : "单跳检索",
      label: raw === "BM25-Retrieval" ? "单跳 · 稠密检索与去噪生成" : "单跳检索",
      color: "cyan",
      description: raw === "BM25-Retrieval"
        ? "多策略查询改写 → 纯稠密召回 → chunk 去重 → dense score 阈值筛选 → 去噪 Prompt → 单次生成。"
        : "执行一次检索并保留候选证据，再生成最终答案。",
    };
  }
  return null;
}

function findRouteStage(stages: RunStage[]) {
  return stages.find((stage) => routePresentation(stage) !== null);
}

function dimensionsOf(stage: RunStage): Record<string, string> {
  if (!stage.dimensions || typeof stage.dimensions !== "object" || Array.isArray(stage.dimensions)) {
    return {};
  }
  return Object.fromEntries(
    Object.entries(stage.dimensions as Record<string, unknown>).map(([key, value]) => [key, String(value)]),
  );
}

function routeRule(stage: RunStage, route: RoutePresentation): string {
  const dimensions = dimensionsOf(stage);
  const highCount = treeDimensionNames.filter((name) => dimensions[name] === "high").length;
  if (stage.stage !== "workflow.adaptive_rag") {
    return "由当前工作流的分类器选择此处理分支。";
  }
  if (route.kind === "simple") {
    return "命中最高优先级规则：commonsense = high 且 ambiguity = low，本次不执行检索。";
  }
  if (route.kind === "tree") {
    return `未命中 Simple；Tree 四个计数维度中有 ${highCount} 个 high，达到 ≥ 3 的阈值，进入 MCTS-SE。`;
  }
  return `未命中 Simple；Tree 四个计数维度中有 ${highCount} 个 high，未达到 ≥ 3 的阈值，进入单跳分支。`;
}

export function RouteBadge({ stages }: { stages?: RunStage[] }) {
  const routeStage = findRouteStage(stages ?? []);
  const route = routeStage ? routePresentation(routeStage) : null;
  if (!routeStage || !route) return null;
  return (
    <Tooltip title={`${route.label}；${routeRule(routeStage, route)}`}>
      <Tag color={route.color} icon={<PartitionOutlined />} className="route-badge">
        {route.shortLabel}
      </Tag>
    </Tooltip>
  );
}

function metric(value: unknown): string | null {
  return typeof value === "number" || typeof value === "string" ? String(value) : null;
}

function AdaptiveRouteResult({ stage }: { stage: RunStage }) {
  const route = routePresentation(stage);
  if (!route) return null;
  const dimensions = dimensionsOf(stage);
  const usage = stage.api_usage && typeof stage.api_usage === "object" && !Array.isArray(stage.api_usage)
    ? stage.api_usage as Record<string, unknown>
    : {};
  const facts = [
    ["检索轮次", metric(stage.retrieval_rounds)],
    ["候选文档", metric(stage.candidate_count)],
    ["阈值后证据", metric(stage.retained_count ?? stage.reranked_count)],
    ["引用数量", metric(stage.citation_count)],
    ["API 调用", metric(usage.calls)],
  ].filter((item): item is [string, string] => item[1] !== null);

  return (
    <section className={`run-route-result is-${route.kind}`} aria-label="本次 AdaptiveRAG 路由">
      <div className="run-route-heading">
        <span><PartitionOutlined /> 本次实际路由</span>
        <Tag color={route.color}>{route.label}</Tag>
      </div>
      {route.raw === "BM25-Retrieval" && (
        <div className="run-route-legacy">
          原始实验标签 <code>BM25-Retrieval</code>：当前系统不执行 BM25、稀疏召回或 RRF。
        </div>
      )}
      <p className="run-route-rule"><strong>命中依据：</strong>{routeRule(stage, route)}</p>
      {dimensionNames.some((name) => dimensions[name]) && (
        <div className="run-route-dimensions" aria-label="五维问题复杂度标签">
          {dimensionNames.map((name) => (
            <div key={name}>
              <span>{name}</span>
              <Tag color={dimensions[name] === "high" ? "gold" : "default"}>
                {dimensions[name] ?? "未知"}
              </Tag>
            </div>
          ))}
        </div>
      )}
      <p className="run-route-description">{route.description}</p>
      {facts.length > 0 && (
        <dl className="run-route-facts">
          {facts.map(([label, value]) => (
            <div key={label}><dt>{label}</dt><dd>{value}</dd></div>
          ))}
        </dl>
      )}
    </section>
  );
}

export function RunTrace({ stages }: { stages: RunStage[] }) {
  const routeStage = findRouteStage(stages);
  return (
    <div className="run-trace">
      {routeStage && <AdaptiveRouteResult stage={routeStage} />}
      <Timeline
        items={stages.map((stage) => {
          const name = String(stage.stage ?? "stage");
          return {
            children: (
              <div className="run-trace-stage">
                <div>
                  <span>{stageLabels[name] ?? name}</span>
                  <Tag bordered={false}>{String(stage.status ?? "completed")}</Tag>
                </div>
                <code>{name}</code>
                {typeof stage.retrieval_mode === "string" && (
                  <p>检索实现：{stage.retrieval_mode}</p>
                )}
              </div>
            ),
          };
        })}
      />
    </div>
  );
}
