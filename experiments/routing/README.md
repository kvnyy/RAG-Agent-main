# Routing experiment: direct-answer admission layer

## Scope and status

The previous complete RQ1 route classifier (direct/single-hop/multi-hop plus source-role selection), its dataset builder, and its scoring CLI have been removed from the active worktree. This protocol now specifies only the first layer of the planned hierarchical router: deciding whether a question may be answered without consulting project evidence. Source-role selection and retrieval-depth classification will be designed and evaluated as later layers.

## Goal and minimal annotation

The gate predicts whether the answer is independent of the current engineering project. Annotation is one Boolean per question; no source roles, evidence coordinates, hop labels, or rationale fields are required.

UTF-8 JSONL schema:

```jsonl
{"qid":"Q001","question":"什么是状态机？","direct_gold":true}
{"qid":"Q002","question":"本项目状态机包含哪些状态？","direct_gold":false}
{"qid":"Q003","question":"看门狗超时时间是多少？","direct_gold":false}
```

`direct_gold=true` means the correct answer does not depend on this project’s implementation, configuration, version, requirements, protocol instance, documents, or runtime state. `false` means project evidence is required or project independence cannot be established. Mixed questions are labeled `false` as a whole. In the engineering-assistant context, an underspecified query about a concrete value or current behavior is also `false`.

Partition development and test data by project, module, or question template where feasible to reduce near-duplicate leakage. Freeze rules and prompts before test evaluation.

## Arms

| Arm | Decision |
| --- | --- |
| `always_retrieve` | Never admits direct answering; conservative reference |
| `llm_project_independence` | Local model grades the question as dependent, uncertain, or clearly independent. Only the last grade admits direct answering. |
| `conservative_hybrid` | Vetoes explicit requests for instance facts; otherwise applies the same model grade. |

The runner does not load corpus contents, instantiate BM25, retrieve evidence, or generate final answers. Classifier transport/schema/model initialization failures fail closed to retrieval and are separately counted.

## Run and score

Use a new output directory under `data/` or outside the repository. If `data/` is not ignored locally, prefer an external directory:

```bash
python -m experiments.cli admission \
  --dataset data/routing/direct-admission/questions.jsonl \
  --output data/routing/direct-admission/run-01 \
  --arms all \
  --model MODEL:TAG

python -m experiments.cli score-admission \
  --run data/routing/direct-admission/run-01 \
  --dataset data/routing/direct-admission/questions.jsonl \
  --output data/routing/direct-admission/score-01
```

Only `always_retrieve` can run without `--model`. Model-based arms use a locally installed Ollama model; no remote model is used. With `--arms all`, the two model arms share one classification per question. A vetoed row in the hybrid arm has no grade and makes no classification call of its own.

## Model selection

This layer is a conservative three-way classifier rather than a long-form generation task. Prefer instruction-tuned local models that follow the Chinese gate prompt and structured-output schema reliably; reasoning/thinking variants that emit long hidden or visible deliberation are not inherently advantageous here and can add latency.

Recommended experiment matrix:

| Role | Model | Purpose |
| --- | --- | --- |
| Primary | `qwen3:4b-instruct` | Balanced Chinese instruction following, latency, and local GPU footprint |
| Capability upper bound | `qwen3:8b` or an equivalent 8B instruct variant | Test whether additional capacity reduces missed retrievals |
| Cross-family baseline | `gemma3:4b` | Check whether conclusions generalize beyond the Qwen family |
| Development smoke test | `qwen3:4b` | Useful for local pipeline checks, but its default thinking behavior may add unnecessary latency |

Choose the final model on the development split using missed retrieval rate, generic pass rate, structured-output failure rate, and mean latency. Missed retrieval rate has priority because false direct admission is the safety-critical error for this gate. Freeze the model, prompt, and veto rules before evaluating the test split.

The exact `--model` value must match a locally installed `ollama list` tag. Each run already records the model name, digest, Ollama version, and inference options in `config.json`, which should be retained with reported results.

## Metrics

Primary metrics:

- **Missed retrieval rate**: project-dependent questions admitted as direct / all project-dependent questions. Lower is safer.
- **Generic pass rate**: project-independent questions admitted as direct / all project-independent questions. Higher avoids more unnecessary retrieval.

Report both so an always-retrieve policy is not presented as a complete solution. Also report confusion counts, direct precision/recall/F1, direct admission rate, unsafe direct rate, failure count/rate, and mean latency. Fail-closed predictions remain in operational binary metrics and are also shown as failures.

The model returns one of three ordered grades (`DEPENDENT`, `UNCERTAIN`, `INDEPENDENT`), encoded as 0, 0.5, and 1 for reporting. These are not probabilities; v2 only admits the top grade and does not tune a continuous threshold. `coverage.json` reports paired veto changes, including blocked incorrect and blocked correct admissions by question ID. Per-arm timing from a shared run does not represent independent deployment latency.

## Boundary

This experiment evaluates only admission to the no-retrieval path. It does not evaluate source selection, single-hop/multi-hop decisions, evidence recall, or answer quality. Those require later routing layers and additional annotations.
