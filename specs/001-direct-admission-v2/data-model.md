# Data Model

- **Question**：非空字符串 `qid`（集合内唯一）、非空字符串 `question`、严格布尔 `direct_gold`。只有评分使用 gold；决策只接收问题。
- **Classification**：`DEPENDENT=0`、`UNCERTAIN=0.5`、`INDEPENDENT=1`。分类失败时档位、分数均空，失败状态保留。档位编码不是概率。
- **Decision row**：`qid × arm` 唯一。互补布尔 `direct_admitted` / `retrieval_triggered`；另含 `status`、`signal`、`model_grade`、`model_score`、`veto_rule`、`model_result_source`（`called/reused/not_needed/unavailable`）、实际 `attempted_calls`、`seconds` 和可选模型诊断。无分类时档位与分数为空，硬否决规则用独立字段。
- **Run config**：实验标识、题集路径与字节哈希、实验臂、模型信息、规则版本、提示与输出结构、三档映射。
- **Coverage**：每臂混淆矩阵、准入率、两类主指标、放行风险、失败与原因统计；若运行包含两个分类臂，追加分别被拦下的错误放行及正确放行题号。零分母输出 `null`。
