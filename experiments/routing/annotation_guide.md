# RQ1 标注规范

本规范固定 `direct / single_hop / multi_hop` 三个标签的语义，避免因为代码实现或关键词规则反过来改变 gold。

## 最小 authoring 格式

`build-rq1` 的输入是 JSON 文件，只保留实验必需字段：

```json
{
  "sources": [
    {"id": "WONIU-MAIN", "path": "01_Core_Woniu/01_Code/MCU_MAIN/main.c", "role": "code", "encoding": "gbk"}
  ],
  "questions": [
    {"qid": "RQ1-WONIU-S01", "question": "main.c中哪些任务按10ms执行？",
     "route_gold": "single_hop", "roles": ["code"],
     "groups": [[{"source_id": "WONIU-MAIN", "unit": "line", "start": 84, "end": 100}]]}
  ]
}
```

- `snapshot` 不手写，由 authoring 文件名（去掉 `.json`）推导；目录和文件名就是版本标识。
- source 的 `format` 可省略（按后缀推导，支持 `.c/.h/.md/.txt/.docx`）；`revision` 可省略，默认 `"1"`。
- `encoding` 只在非 UTF-8 源码（如 GBK）时需要写。
- `roles`、`groups` 为空时可省略，但非 direct 题不能两者都空。

## 三类路由标签

### direct

回答不依赖当前项目的冻结语料即可完成，例如通用概念定义、与项目无关的常识题目。

- 项目事实题不能因为模型“可能知道”就标为 direct。
- direct 题目的 `roles` 和 `groups` 必须为空。
- `needs_retrieval` 由构建脚本自动设为 false。

### single_hop

一次检索轮次即可获得回答所需证据。

- 即使证据分布在多个文件、多个 role 或多个证据组，只要一次查询就能拿到，仍标 single_hop。
- 不能因为来源多、证据组多就自动判为 multi_hop。
- `needs_retrieval` 自动设为 true。

### multi_hop

必须利用第一轮检索得到的实体、符号、版本或关系作为后续查询锚点，答案依赖后续检索证据。

- 多来源本身不构成 multi_hop，只有存在“先查 A，再用 A 的结果定位 B”的顺序依赖才成立。
- 标注时把两个跳的必需证据分别放进不同的 `groups`。

## 来源角色

`roles` 使用 `backend.evidence.Role` 的取值：

- `code`：真实产品 C 源码或头文件
- `requirement`：需求、规格书
- `protocol`：协议、AT 指令、OTA 文档
- `doc`：产品说明、手册
- `runtime`：实测记录，仅在冻结语料确实提供运行记录时使用
- `wiki`：页面级语境，不进入候选；只在明确设计消融时使用

## 证据组

`groups` 是一个非空等价定位列表的列表。每个内层组表示一个必要证据要求，组内任一坐标被同源片段完整覆盖即视为命中。

每条定位坐标：

```json
{"source_id": "SRC-ID", "unit": "line", "start": 10, "end": 20}
```

- `unit` 只能是 `line` 或 `paragraph`
- 坐标为包含首尾的 1-based 区间
- 坐标必须落在冻结语料覆盖范围内
- 多个等价位置可放在同一组；不同必要证据放在不同组

## 数据集划分建议

- Woniu 主集用于主实验
- CRN5270 用于同类净水机跨项目泛化
- TL2821 用于跨产品、跨芯片迁移
- 三类路由标签在正式测试集中都应有样本
- 不把 AI 生成候选代码、编译产物、备份和版本不清的文件放入正式 gold
