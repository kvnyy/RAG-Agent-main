# Quickstart 验证

从仓库根目录使用 Python 3.12（如缺依赖，先 `python -m pip install -r requirements.txt`）：

```sh
python -m experiments.cli --help
python -m pytest -q tests/research/test_direct_admission.py
python -m pytest -q
python -m ruff check backend experiments tests/research
```

这些测试不需要 Ollama。阶段回归使用替身检查三档、否决、失败回退、同题共享分类和手算评分；正式题集的质量不由替身测试证明。

准备一份最小 UTF-8 JSONL（格式见 [data-model.md](data-model.md)），例如保存于 `data/admission-v2/questions.jsonl`。使用尚不存在的输出目录：

```sh
python -m experiments.cli admission --dataset data/admission-v2/questions.jsonl --output data/admission-v2/baseline --arms always_retrieve
python -m experiments.cli score-admission --dataset data/admission-v2/questions.jsonl --run data/admission-v2/baseline --output data/admission-v2/score
```

预期行数等于题数，无模型调用，不放行任何题，放行风险未定义。自动化测试使用临时目录走相同无模型 CLI 路径。需另行授权的实际模型评估使用冻结题集和 `--arms all --model NAME:TAG`，仍不执行检索。
