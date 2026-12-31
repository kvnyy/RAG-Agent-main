# CLI and Classification Contract

- `python -m experiments.cli admission --dataset PATH --output PATH [--arms all|always_retrieve|llm_project_independence|conservative_hybrid] [--model NAME:TAG]`。默认 `all`；两类模型臂与 `all` 需要已安装本地模型名。基线不需要模型。输出目录需尚不存在且位于 `data/` 下或仓库外；若本地未忽略 `data/`，建议使用仓库外目录。产出 `rows.jsonl`、`config.json`、`arms.json`。
- `python -m experiments.cli score-admission --dataset PATH --run PATH --output PATH`。校验数据字节哈希及题×臂槽位；输出 `coverage.json`。v1 不迁移或混入 v2 对照，v1 评分可保留原有口径。
- 单臂 `admit(question, arm, model=None)` 结果维持 `(decision, diagnostics)`。多臂可共享结果：同题分类至多调用一次；硬否决只适用混合臂；拒绝或故障均要求检索；当前不执行检索。
- 模型成功值必须恰好包含枚举字段 `grade`，例如 `{"grade":"INDEPENDENT"}`；其他形状 fail closed。`model_score` 仅由代码映射。
- 三个臂分别为始终检索、仅模型、硬否决再分类。配对报告只在同时包含两个模型臂时产生；完整方案不应额外放行题目。

字段见 [data-model.md](../data-model.md)。
