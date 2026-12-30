# RQ1标注规范

本规范固定 `direct / single_hop / multi_hop`三个标签的语义，避免因为代码实现或关键词规则反过来改变 gold。

##三类路由标签

### direct

回答不依赖当前项目的冻结语料即可完成，例如通用概念定义、与项目无关的常识题目。

-项目事实题不能因为模型"可能知道"就标为 direct。
- direct题目的 `roles`和 `groups`必须为空。
- `needs_retrieval`由构建脚本自动设为 false。

### single_hop

一次检索轮次即可获得回答所需证据。

-即使证据分布在多个文件、多个 role或多个证据组，只要一次查询就能拿到，仍标 single_hop。
-不能因为来源多、证据组多就自动判为 multi_hop。
- `needs_retrieval`自动设为 true。

### multi_hop

必须利用第一轮检索得到的实体、符号、版本或关系作为后续查询锚点，答案依赖后续检索证据。

-每条 multi_hop必须填写 `hop_rationale`，说明顺序依赖。
-多来源本身不构成 multi_hop，只有存在"先查 A再用 A的结果定位 B"的顺序依赖才成立。
- `needs_retrieval`自动设为 true。

##来源角色

`roles`使用 `backend.evidence.Role`的取值：

- `code`：真实产品 C源码或头文件
- `requirement`：需求、规格书
- `protocol`：协议、AT指令、OTA文档
- `doc`：产品说明、手册
- `runtime`：实测记录，仅在冻结语料确实提供运行记录时使用
- `wiki`：页面级语境，不进入候选；只在明确设计消融时使用

##证据组

`groups`是一个非空等价定位列表的列表。每个内层组表示一个必要证据要求，组内任一坐标被同源片段完整覆盖即视为命中。

每条定位坐标：

```json
{"source_id": "SRC-ID", "unit": "line", "start":10, "end":20}
```

- `unit`只能是 `line`或 `paragraph`
-坐标为包含首尾的1-based区间
-坐标必须落在冻结语料覆盖范围内
-多个等价位置可放在同一组；不同必要证据放在不同组

##人工审核状态

只有 `verification_status`为 `human_verified`的题目允许进入冻结 gold。自动提取或模型生成的候选关系不得直接当作 gold。

##数据集划分建议

- Woniu主集用于主实验
- CRN5270用于同类净水机跨项目泛化
- TL2821用于跨产品、跨芯片迁移
-三类路由标签在正式测试集中都应有样本
-不把 AI生成候选代码、编译产物、备份和版本不清的文件放入正式 gold
