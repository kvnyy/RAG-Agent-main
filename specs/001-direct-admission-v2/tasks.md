# Tasks: 单轮直接回答准入 v2

**Input**: [规范](spec.md)、[计划](plan.md)、[接口](contracts/admission.md)、[数据模型](data-model.md)

## Phase 1: Setup

- [X] T001 核对 `.gitignore` 的 Python/数据忽略项、现有分支与 Python 3.12、pytest、Ruff 环境。

## Phase 2: Foundational

- [X] T002 在 `tests/research/` 建立当前离线测试和 lint 基线，不运行 Ollama。

## Phase 3: US1 单轮三档准入（P1 / MVP）

**独立验证**：用 FakeModel 验证边界及三档，不依赖 CLI 或语料。

- [X] T003 [US1] 先在 `tests/research/test_direct_admission.py` 测试三档、旧格式/非法枚举、窄 veto 正反例、混合题、自足题及失败回退；确认预期失败。
- [X] T004 [US1] 在 `experiments/routing/layers/direct.py` 移除白名单；实现 `DEPENDENT=0`、`UNCERTAIN=0.5`、`INDEPENDENT=1`、硬否决和分档决策，并验证 T003；失败和未分类的档位/分值为空。

## Phase 4: US2 同题配对运行（P2）

**独立验证**：对固定题集核对三臂的槽位、调用次数和分类来源。

- [X] T005 [US2] 在 `tests/research/test_direct_admission.py` 先测 3N 条唯一记录、同题共享成功及失败、单独混合臂硬否决零分类、无模型 CLI；确认预期失败。
- [X] T006 [US2] 在 `experiments/routing/admission_experiment.py` 集成按题共享分类、`model_result_source`（`called/reused/not_needed/unavailable`）、实际调用数、v2 运行配置和槽位记录，且不把金标传给判定。
- [X] T007 [US2] 在 `experiments/cli.py` 更新实验版本与三个臂的参数选择，验证本阶段；模型臂需要模型，基线不需要。

## Phase 5: US3 评分与复核（P3）

**独立验证**：用固定产物手算指标并触发哈希、槽位和数据格式异常。

- [X] T008 [US3] 在 `tests/research/test_direct_admission.py` 先测配对计数和题号、零分母、哈希、缺/重复槽位、非法预测及旧产物；确认预期失败。
- [X] T009 [US3] 在 `experiments/routing/admission_experiment.py` 校验输入和预测，生成混淆计数、指标、分档/故障/规则统计及配对变化，分母为零用 `null`；保留原有 v1 评分口径并验证本阶段。

## Phase 6: Polish

- [X] T010 [P] 同步 `README.md`、`experiments/routing/README.md`、`experiments/routing/direct-admission.md`、`experiments/routing/annotation_guide.md`。
- [X] T011 [P] 局部更新 `一、论文文案.md` 的第一层，区分实际实现与后续设计。
- [X] T012 执行 `specs/001-direct-admission-v2/quickstart.md` 的离线检查；核对范围与任务状态，说明未执行真实 Ollama 实验。

## Dependencies & Execution Order

T001 → T002 → US1 → US2 → US3 → 文档 → T012。每个故事先运行新测试再实现，复用同一测试文件，不并行修改。T010、T011 可并行（操作不同文档）。MVP 为 US1；后续依次交付对照与复核。
