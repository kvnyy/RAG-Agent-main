# RQ2：条件与证据核验

**假设：** 在候选完全相同的情况下，显式核对触发条件、来源角色和发行版，再逐结论绑定原文，可以减少错引和无依据的工程断言。

```text
python -m backend.cli verification --snapshot-root SNAPSHOT_DIR --manifest manifest.json --questions questions.json --model MODEL:TAG --output data/rq2
python -m backend.cli blind --run data/rq2 --output data/rq2-review
```

- **对照：** `concat` 按原序作答；`verify` 增加条件、角色、版本核验指令。同题两臂共用有序候选、模型、生成参数、JSON 结构和候选上限。原序组同样要求引用，不用常识补工程事实。提示本身长度可以不同，记录 token 和截断状态，不重试筛选。通用概念题不是本实验对象，保留跳过状态。
- **机械检查：** ID 必须属于候选，逐字引用须在原文坐标内，来源角色要对应规定、实现或实测；对齐未知不能判定规定与实现一致。显式清单条件不匹配会被阻止。通过机械检查只表示可送语义复核，不表示结论正确。
- **独立盲评：** `review.jsonl` 不含方法名，评完再用 `unblind.json` 配对。逐条记录原文是否支持结论、关键条件是否遗漏、是否有无据断言以及是否恰当部分作答。引用支持率以已审引用为分母；条件遗漏率以有关键条件标注的题为分母。报告有效、无答案、截断、未评数量，下一步以人工语义复核为准，不自动把结构分换成准确率。
- **状态：** 合成测试覆盖候选一致、错条件、引用无效和发行版未知。真实盲评、Chain-of-Note 和 InstructRAG 等独立对照尚未运行。
