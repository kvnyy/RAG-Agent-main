# Implementation Plan: 单轮直接回答准入 v2

**Branch**: `feature/code-repo-onboarding` | **Date**: 2026-12-31 | **Spec**: [spec.md](spec.md)

**Input**: 经确认的单轮准入设计与本功能规范。

## Summary

用窄范围项目事实硬否决与本地模型三档分类取代术语白名单。两个分类臂在同题上共享结果，评分单独计算硬否决的收益和代价。

## Technical Context

- **Language/Version**: Python 3.12；沿用现有标准库和依赖。
- **Primary Dependencies**: `experiments.common.model.Ollama`、结构化输出辅助函数；仅连接本地 Ollama。
- **Storage**: UTF-8 问题 JSONL、版本化运行记录与 JSON 评分。
- **Testing**: pytest、FakeModel、无模型 CLI 验证、Ruff。
- **Target / Project Type**: 本地离线研究 CLI；不改应用。
- **Performance**: 多臂每题最多一次分类调用；不从共享运行外推独立部署时延。
- **Constraints / Scope**: 单轮，无历史/快照元信息，无语料、索引、检索或最终答案；不连接后两层。

## Constitution Check

通过：阶段隔离；冻结并校验问题输入而不加载本阶段无需的工程快照正文；不使用远程模型；金标与决策分离；失败明示且留在二元评分分母；用离线测试验证行为而非宣称实证风险。本设计未引入新的服务或架构例外。

## Project Structure

- 设计产物：[research.md](research.md)、[data-model.md](data-model.md)、[contracts/admission.md](contracts/admission.md)、[quickstart.md](quickstart.md)、后续 `tasks.md`。
- 核心：`experiments/routing/layers/direct.py`，提供硬否决与三档分类，保留 `admit` 入口，并提供同题多臂路径复用模型结果。
- 集成：`experiments/routing/admission_experiment.py` 和 `experiments/cli.py`，保留入口、最小问题格式、模型注入及运行校验；写入 v2 配置和行记录，通过评分输出配对变化。
- 验证：`tests/research/test_direct_admission.py` 在每个阶段先加回归测试，再修改对应实现。
- 同步：根 README、路由 README、准入实验与标注说明、`一、论文文案.md` 第一层相关段落。

## Implementation Order

1. 确认工具、忽略项及特性任务可用。
2. 测试并实现 veto、三档和回退。
3. 测试并实现配对运行、CLI 和版本化记录。
4. 测试并实现完整性校验、评分与差异列表。
5. 同步文档并运行 quickstart 的无模型检查与全量验证。真实模型对照留待另行授权。
