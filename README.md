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
python -m backend.cli routing --snapshot-root SNAPSHOT_DIR --manifest manifest.json --questions questions.json --output data/routing-01
python -m backend.cli verification --snapshot-root SNAPSHOT_DIR --manifest manifest.json --questions questions.json --model MODEL:TAG --output data/verification-01
python -m backend.cli iteration --snapshot-root SNAPSHOT_DIR --manifest manifest.json --questions questions.json --model MODEL:TAG --output data/iteration-01
python -m backend.cli score --run data/routing-01 --gold gold.json --output data/routing-01-score
python -m backend.cli blind --run data/verification-01 --output data/verification-01-review
```

## 输入与输出

- **快照清单**：UTF-8 JSON，包含 `snapshot` 和 `files`。每条文件记录包含 `id`（唯一）、`path`（相对快照根目录）、`role`（`code`、`requirement`、`protocol`、`doc`、`runtime`、`wiki` 之一）、`format`（`c`、`markdown`、`text`、`docx` 之一）、`revision`、原始字节的 `sha256`。`release` 为已知与其他资料对齐的发行版，否则填 `null` 或省略；`encoding` 默认 `utf-8-sig`；`conditions` 可选，仅填写**对整份文件成立**的条件。解析不运行目标代码。引用坐标为包含首尾的 1-based 行号或 DOCX 物理段落序号。Wiki 不进候选。
- **题面**：JSON 数组，例如 `[{"qid":"Q01","question":"固件源码如何退出自动冲洗？"}]`。运行器拒绝额外字段，题面文件不放金标。
- **可选金标**：独立 JSON，包含 `snapshot`、题面文件原始字节的 `questions_sha256` 与 `questions`。每题记录 `qid`、必需 `roles`、`groups`（必要证据组），可选 `needs_retrieval`（明确标记是否应检索）。每个组是一个非空的等价定位列表，如 `[{"source_id":"FW01","unit":"line","start":12,"end":16}]`。未标注证据组填空列表，不计入证据召回分母。`score` 只做检索触发、来源与坐标评分，不等同语义评分。
- **产物**：每次使用新的本地输出目录；仓库内只写 Git 忽略的 `data/`。各组逐题记录在 `rows.jsonl`，模型和输入摘要在 `config.json`，冻结校验在 `seal.json`，调用、状态和预算汇总在 `summary.json`。`blind` 输出待人工复核的 `review.jsonl` 与单独的 `unblind.json`；评完再揭盲。原文、金标和输出不入库。

**验证范围：** 三个流程有合成固件测试；新真实数据集待提供。当前可运行的检索是 BM25 对照，不代表已经实现或评估混合召回、论文外部基线或跨工程泛化。
