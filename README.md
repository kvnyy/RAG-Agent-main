# 固件证据问答研究

本仓库保留面向固定版本嵌入式固件源码与项目文档的研究模块，并将实验实现放在独立的 `experiments` Python 包中，避免与应用代码混置。当前可运行的实验聚焦于第一层直接回答准入：判断问题是否可脱离当前工程证据回答。旧 RQ1 完整来源路由、RQ1 数据集构建及依赖它的 RQ2/RQ3 CLI 入口已移除；后续分层路由完成后再恢复对应实验入口。

## 当前结构

| 模块 | 位置 | 状态 |
|---|---|---|
| 第一层：直接回答准入 | `experiments/routing/layers/direct.py` | 可运行，二元 direct/retrieve 实验 |
| 语料、证据、模型和检索基础设施 | `experiments/common/` | 保留为实验共享模块 |
| 条件证据核验 | `experiments/verification/verification.py` | 算法模块保留，CLI 待新路由接入 |
| 迭代检索与停止 | `experiments/iteration/iteration.py` | 算法模块保留，CLI 待新路由接入 |

## 快速开始

从仓库根目录运行，建议使用 Python 3.12。

```bash
python -m pip install -r requirements.txt
python -m experiments.cli --help
python -m pytest -q
python -m ruff check backend experiments tests/research
```

第一层实验数据只需 UTF-8 JSONL，每行包含 `qid`、`question`、`direct_gold`。例如：

```jsonl
{"qid":"Q001","question":"什么是状态机？","direct_gold":true}
{"qid":"Q002","question":"本项目状态机有哪些状态？","direct_gold":false}
```

运行始终检索基线无需模型：

```bash
python -m experiments.cli admission \
  --dataset data/routing/direct-admission/questions.jsonl \
  --output data/routing/direct-admission/run-baseline \
  --arms always_retrieve

python -m experiments.cli score-admission \
  --run data/routing/direct-admission/run-baseline \
  --dataset data/routing/direct-admission/questions.jsonl \
  --output data/routing/direct-admission/score-baseline
```

运行模型臂需使用本机 Ollama 已安装的模型和标签：

```bash
python -m experiments.cli admission \
  --dataset data/routing/direct-admission/questions.jsonl \
  --output data/routing/direct-admission/run-01 \
  --arms all \
  --model MODEL:TAG
```

实验运行和评分输出目录须为尚不存在的新目录，放在仓库 `data/` 下或仓库之外。若本地未忽略 `data/`，建议使用仓库外目录，避免误提交产物。准入实验只分类问题，不载入工程语料、不执行 BM25，也不生成答案。`verification` 和 `iteration` 算法模块仍在，但旧 CLI 阶段因依赖已移除的完整路由器而暂不可运行。
