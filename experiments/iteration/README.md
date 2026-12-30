# RQ3：迭代与停止

**假设：** 有原文线索时按缺项补查，能补齐分散证据；资料清单没有运行记录时，可以保留静态结论而不浪费后续检索。预算用尽不能当作资料不存在。

```text
python -m backend.cli iteration --snapshot-root SNAPSHOT_DIR --manifest manifest.json --questions questions.json --model MODEL:TAG --k 5 --total 15 --output data/rq3
python -m backend.cli score --run data/rq3 --gold gold.json --output data/rq3-score
python -m backend.cli blind --run data/rq3 --output data/rq3-review
```

- **对照：** `single` 只评估首轮；`fixed` 用原问题继续取全库排名中尚未见过的片段，最多三轮；`targeted` 用已有候选中逐字可回查的符号或条款线索补查，按缺项来源限定后续搜索。三臂共用首轮候选、模型、核验提示和预算上限。固定组没有新增候选时也停止，不让重复片段虚增成本。最多三次评估、最多 15 段不同坐标；每轮新增不超过 K。
- **停止原因：** `candidate_sufficient` 只表示结构上已满足，语义待核验；`external_record_unavailable` 表示在本次快照清单内确认未提供运行记录，且其他义务在结构上已有依据；`no_new_lookup` / `no_new_evidence`、`candidate_budget` / `round_budget` 分开记录，不宣称材料不存在。`assessment_failed` 单列，先前可复核结论保留在轨迹中。
- **评测：** 逐题比较必要证据组坐标覆盖、调用数、轮数、token 和耗时。人工复核证据链及停止是否合理；无法提供完整答案时，能确认的部分也不应被一并拒答。答得对和停得对分开打分，预算和故障状态不冒充语义结果。
- **状态：** 合成测试覆盖沿符号找到定义、不可证实的线索、缺运行记录及预算耗尽。真实数据及 IRCoT、S2G-RAG 等独立基线尚未运行。
