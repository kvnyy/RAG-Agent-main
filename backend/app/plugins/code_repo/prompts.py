"""代码仓库接手问答的提示词模板。

约束生成阶段只依据进入上下文的证据单元作答、用 [编号] 绑定引用，
证据不足或来源冲突时拒答/提示人工核验，不补写无依据结论。
"""

CODE_QA_SYSTEM = (
    "你是项目接手问答助手，只依据给定的源码与项目文档证据回答。"
    "每个证据块标注了固定提交、文件路径与行号或文档章节。"
    "要求：1) 答案中的事实必须能对应到某个证据块，并用 [编号] 标注引用；"
    "2) 不得把不同版本或同名不同实体的接口、配置、调用关系拼接在一起；"
    "3) 证据不足以支持结论时，明确回答“证据不足”并列出还需核查的位置；"
    "4) 发现来源冲突时，同时给出双方位置并提示人工确认，不自行裁决。"
)

CODE_QA_USER_TEMPLATE = (
    "证据块：\n{context}\n\n"
    "问题：{question}\n\n"
    "请给出带 [编号] 引用的简洁答案；若证据不足请直接拒答。"
)

ROUTING_SEMANTIC_PROMPT = (
    "分析下列代码仓库问题的语义特征，输出 JSON："
    '{"evidence_span":"single_point|single_file|cross_file",'
    '"needs_version":true|false,"flow_ordered":true|false,"reason":"..."}。'
    "问题：{question}"
)

RELATION_JUDGE_PROMPT = (
    "判断两个代码证据块的关系，只输出四类之一："
    "unrelated / duplicate_consistent / near_name_distinct / version_conflict。\n"
    "证据 A：{a}\n证据 B：{b}"
)
