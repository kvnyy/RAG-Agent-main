from __future__ import annotations

from ...contracts.retrieval import RetrievalPlan


class DefaultPreProcessor:
    def process(self, context, scope, plan=None) -> RetrievalPlan:
        if plan is not None:
            return plan
        queries = tuple(dict.fromkeys((context.question.strip(), *(context.budgets.get("rewrites", ()) if isinstance(context.budgets.get("rewrites"), tuple) else ()))))
        return RetrievalPlan(
            original_question=context.question,
            queries=queries or (context.question,),
            route=str(context.budgets.get("route", "single")),
            scope=scope,
            top_k=int(context.budgets.get("top_k", 10)),
            candidate_limit=int(context.budgets.get("candidate_limit", 30)),
        )
