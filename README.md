# 固件证据问答实验

给定**固定版本**的嵌入式固件源码与项目文档，研究问答系统该查哪些来源、如何用原文支持条件化结论，以及何时应补查或停止。研究依据见 [方法.md](方法.md)。这不是 Web 平台，不依赖数据库、任务队列或前端。

| 模块 | 实现 | 实验协议 |
|---|---|---|
| RQ1 来源路由 | [routing.py](backend/routing.py) | [全库 BM25 vs 按意图选源](experiments/routing/README.md) |
| RQ2 条件核验 | [verification.py](backend/verification.py) | [固定候选：原序直答 vs 条件核验](experiments/verification/README.md) |
| RQ3 迭代与停止 | [iteration.py](backend/iteration.py) | [单轮、固定最多三轮、按缺项补查](experiments/iteration/README.md) |

## 快速开始

从仓库根目录运行，建议使用 Python 3.12。

```text
python -m pip install -r requirements.txt
python -m backend.cli --help
python -m pytest -q
python -m ruff check backend tests/research
```

Tree-sitter C 未安装时，源码按行窗口切分并在结果中明确标记；要固定函数级切分，额外安装 `tree-sitter==0.25.2 tree-sitter-c==0.24.1` 并检查副产物 `locator_kinds`。检索阶段不需要模型。核验和迭代需要本机 Ollama（`127.0.0.1:11434`），`--model` 指向**已安装**的模型和标签，不在线下载，也不发送数据到远程服务。

```text
python -m backend.cli routing --dataset dataset.json --output data/routing-01
python -m backend.cli verification --dataset dataset.json --model MODEL:TAG --output data/verification-01
python -m backend.cli iteration --dataset dataset.json --model MODEL:TAG --output data/iteration-01
python -m backend.cli score --run data/routing-01 --dataset dataset.json --output data/routing-01-score
python -m backend.cli blind --run data/verification-01 --output data/verification-01-review
```

## 输入与输出

- **数据集文件**：一个 `dataset.json`，由 `build-rq1` 生成，包含 `snapshot`、`source_root`、`files`、`questions`、`gold`。`files` 每条记录有 `id`（唯一）、`path`（相对 `source_root`）、`role`（`code`/`requirement`/`protocol`/`doc`/`runtime`/`wiki`）、`format`（`c`/`markdown`/`text`/`docx`）、`revision`、`sha256`，可选 `release`、`encoding`、`conditions`。引用坐标为包含首尾的 1-based 行号或 DOCX 段落序号。
- **题目**：`questions` 数组，每项只有 `{"qid", "question"}`。
- **金标**：`gold` 数组，每题有 `qid`、`route_gold`（`direct`/`single_hop`/`multi_hop`）、`needs_retrieval`、`roles`、`groups`。每个 group 是非空的等价定位列表，如 `[{"source_id":"FW01","unit":"line","start":12,"end":16}]`。`score` 只做检索触发、来源与坐标评分，不等同语义评分。
- **产物**：每次使用新的本地输出目录；仓库内只写 Git 忽略的 `data/`。运行结果在 `rows.jsonl`（每行一个题/臂），各臂列表在 `arms.json`；评分结果在 `coverage.json`。`blind` 输出 `review.jsonl` 与单独的 `unblind.json`。

**验证范围：** 三个流程有合成固件测试；新真实数据集待提供。当前可运行的检索是 BM25 对照，不代表已经实现或评估混合召回、论文外部基线或跨工程泛化。
