from __future__ import annotations

from dataclasses import replace


class RetrievalPipeline:
    def __init__(self, preprocessors, retrievers, postprocessor, *, allow_partial: bool = False):
        if isinstance(preprocessors, (list, tuple)):
            self.preprocessors = tuple(preprocessors)
        else:
            self.preprocessors = (preprocessors,)
        self.retrievers = tuple(retrievers)
        self.postprocessor = postprocessor
        self.allow_partial = allow_partial

    def run(self, context, scope):
        plan = None
        for preprocessor in self.preprocessors:
            plan = preprocessor.process(context, scope, plan)
        candidates = []
        trace = []
        for retriever in self.retrievers:
            try:
                candidates.extend(retriever.retrieve(plan))
            except Exception as exc:
                if not self.allow_partial:
                    raise
                fallback = "partial_retriever_timeout" if isinstance(exc, TimeoutError) else "partial_retriever_error"
                trace.append({"stage": "retrieve", "retriever": retriever.__class__.__name__, "fallback": fallback, "error_code": type(exc).__name__})
        already_fused = any("rrf" in getattr(retriever, "capabilities", frozenset()) for retriever in self.retrievers)
        result = self.postprocessor.process(candidates, plan, already_fused=already_fused)
        return replace(result, trace=tuple(trace) + tuple(result.trace))
