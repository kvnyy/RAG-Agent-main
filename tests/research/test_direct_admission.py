from __future__ import annotations

import json
import subprocess
import sys
from argparse import Namespace
from hashlib import sha256
from pathlib import Path
from typing import ClassVar

import pytest

from experiments.common import retrieval
from experiments.routing import admission_experiment
from experiments.routing.layers import direct


class FakeModel:
    info: ClassVar[dict] = {"model": "fake-local", "digest": "test"}

    def __init__(self, result):
        self.result = result
        self.calls = []

    def chat(self, system, payload, schema):
        self.calls.append((system, payload, schema))
        if isinstance(self.result, Exception):
            raise self.result
        return self.result

    def assert_unchanged(self):
        pass


@pytest.mark.parametrize(
    ("grade", "score", "admitted"),
    [("DEPENDENT", 0, False), ("UNCERTAIN", 0.5, False), ("INDEPENDENT", 1, True)],
)
def test_llm_gate_asks_project_independence_and_parses_grade(grade, score, admitted):
    model = FakeModel({"status": "ok", "value": {"grade": grade}})
    question = "看门狗为什么一般需要超时？"
    decision, result = direct.admit(question, "llm_project_independence", model)

    assert decision.direct is admitted
    assert decision.retrieval_required is not admitted
    assert decision.status == "ok"
    assert decision.model_grade == grade
    assert decision.model_score == score
    assert decision.model_result_source == "called"
    assert result["status"] == "ok"
    system, payload, schema = model.calls[0]
    assert payload == {"question": question}
    assert schema == direct.GATE_SCHEMA
    assert "是否依赖当前工程项目" in system


@pytest.mark.parametrize("question", [
    "本固件启用了哪些中断？",
    "本固件 watchdog 超时时间是多少？",
    "本项目是否符合 REQ-42？",
    "`src/timer.c` 里的超时值是多少？",
    "请问 timer.c 中是如何配置超时的？",
    "什么是中断，以及本固件启用了哪些中断？",
    "什么是中断以及本固件启用了哪些中断？",
])
def test_hybrid_veto_precedes_llm(question):
    model = FakeModel({"status": "ok", "value": {"grade": "INDEPENDENT"}})
    decision, result = direct.admit(question, "conservative_hybrid", model)

    assert decision.direct is False
    assert decision.status == "ok"
    assert decision.signal == "project_dependency_veto"
    assert decision.veto_rule is not None
    assert decision.model_grade is None
    assert decision.model_score is None
    assert decision.model_result_source == "not_needed"
    assert decision.attempted_calls == 0
    assert result is None
    assert model.calls == []


@pytest.mark.parametrize("question", [
    "什么是状态机？",
    "为了看懂本项目，什么是中断？",
    "`.c` 和 `.h` 文件一般有什么区别？",
    "日志级别、默认值和 foo_bar 这类变量名分别是什么意思？",
    "引用‘本固件启用了哪些中断？’作为例子，说明中断是什么。",
    "假设本固件启用了三个中断，禁用一个后还剩几个？",
    "解释这句已给定的配置：本固件已启用 IRQ0。",
])
def test_hybrid_uses_classifier_instead_of_term_rules(question):
    model = FakeModel({"status": "ok", "value": {"grade": "INDEPENDENT"}})
    decision, _ = direct.admit(question, "conservative_hybrid", model)

    assert decision.direct is True
    assert decision.veto_rule is None
    assert decision.model_grade == "INDEPENDENT"
    assert len(model.calls) == 1


@pytest.mark.parametrize("result", [{"status": "transport_error"}, RuntimeError("failed"), None])
def test_model_failure_fails_closed_and_is_preserved(result):
    model = FakeModel(result)
    decision, diagnostics = direct.admit("什么是 CRC 的一般作用？", "llm_project_independence", model)

    assert decision.direct is False
    assert decision.retrieval_required is True
    assert decision.status != "ok"
    assert decision.status == diagnostics["status"]
    assert decision.model_grade is None
    assert decision.model_score is None
    assert decision.attempted_calls == 1


@pytest.mark.parametrize("value", [
    {"direct": True}, {"grade": True}, {"grade": "unknown"},
    {"grade": "INDEPENDENT", "extra": 1}, {"grade": []}, None,
])
def test_invalid_model_output_fails_closed(value):
    model = FakeModel({"status": "ok", "value": value})
    decision, result = direct.admit("问题", "llm_project_independence", model)

    assert decision.direct is False
    assert decision.status == "invalid_output"
    assert decision.model_score is None
    assert result["status"] == "invalid_output"


def _dataset(path: Path):
    rows = [
        {"qid": "Q1", "question": "什么是状态机？", "direct_gold": True},
        {"qid": "Q2", "question": "本项目状态机有哪些状态？", "direct_gold": False},
        {"qid": "Q3", "question": "CRC 的概念是什么？", "direct_gold": True},
        {"qid": "Q4", "question": "超时时间是多少？", "direct_gold": False},
    ]
    path.write_text("\n".join(json.dumps(row, ensure_ascii=False) for row in rows) + "\n", encoding="utf-8")
    return rows


def test_dataset_requires_only_qid_question_and_boolean_direct_gold(tmp_path):
    path = tmp_path / "questions.jsonl"
    path.write_text(json.dumps({"qid": "Q1", "question": "什么是状态机？", "direct_gold": True}), encoding="utf-8")
    rows = admission_experiment._load_jsonl(path)
    assert rows == [{"qid": "Q1", "question": "什么是状态机？", "direct_gold": True}]

    path.write_text(json.dumps({"qid": "Q1", "question": "什么是状态机？", "direct_gold": 1}), encoding="utf-8")
    with pytest.raises(ValueError, match="direct_gold must be boolean"):
        admission_experiment._load_jsonl(path)


def test_metrics_report_both_error_directions():
    metrics = admission_experiment._metrics([
        (True, True), (False, True), (True, False), (False, False),
    ])
    assert (metrics["tp"], metrics["fp"], metrics["fn"], metrics["tn"]) == (1, 1, 1, 1)
    assert metrics["missed_retrieval_rate"] == pytest.approx(0.5)
    assert metrics["generic_pass_rate"] == pytest.approx(0.5)
    assert metrics["unsafe_direct_rate"] == pytest.approx(0.5)


def _read_rows(path):
    return [json.loads(line) for line in (path / "rows.jsonl").read_text(encoding="utf-8").splitlines()]


@pytest.mark.parametrize("status", ["ok", "transport_error"])
def test_all_arms_share_one_classification_per_question(tmp_path, status):
    dataset = tmp_path / "questions.jsonl"
    questions = _dataset(dataset)
    model = FakeModel({"status": status, "value": {"grade": "INDEPENDENT"}})
    out = tmp_path / "run"
    admission_experiment.run(Namespace(dataset=dataset, output=out, arms="all", model="fake"), lambda _: model)
    rows = _read_rows(out)
    by_slot = {(row["qid"], row["arm"]): row for row in rows}
    assert len(by_slot) == len(rows) == 3 * len(questions)
    assert len(model.calls) == sum(row["attempted_calls"] for row in rows) == len(questions)
    for question, (_, payload, _) in zip(questions, model.calls, strict=True):
        assert payload == {"question": question["question"]}
        qid = question["qid"]
        baseline = by_slot[qid, "always_retrieve"]
        llm = by_slot[qid, "llm_project_independence"]
        hybrid = by_slot[qid, "conservative_hybrid"]
        assert baseline["model_result_source"] == "not_needed"
        assert llm["model_result_source"] == "called"
        assert llm["direct_admitted"] is (status == "ok")
        if qid == "Q2":
            assert hybrid["veto_rule"] == "anchored_project_fact"
            assert hybrid["status"] == "ok"
            assert hybrid["model_grade"] is None and hybrid["model_score"] is None
            assert hybrid["model_result_source"] == "not_needed"
        else:
            assert hybrid["model_result_source"] == "reused"
            for field in ("direct_admitted", "status", "model_grade", "model_score"):
                assert hybrid[field] == llm[field]
        assert hybrid["attempted_calls"] == 0
    config = json.loads((out / "config.json").read_text(encoding="utf-8"))
    assert config["experiment"] == "direct-admission-v2"
    assert config["grade_scores"] == {"DEPENDENT": 0, "UNCERTAIN": 0.5, "INDEPENDENT": 1}
    assert config["veto_rule_version"] == direct.VETO_RULE_VERSION


def test_hybrid_only_does_not_classify_vetoed_question(tmp_path):
    dataset = tmp_path / "questions.jsonl"
    dataset.write_text(json.dumps({"qid": "Q1", "question": "本固件启用了哪些中断？", "direct_gold": False}),
                       encoding="utf-8")
    model = FakeModel(RuntimeError("must not classify"))
    out = tmp_path / "run"
    admission_experiment.run(
        Namespace(dataset=dataset, output=out, arms="conservative_hybrid", model="fake"), lambda _: model,
    )
    row, = _read_rows(out)
    assert row["veto_rule"] == "anchored_project_fact"
    assert row["status"] == "ok" and row["attempted_calls"] == 0
    assert model.calls == []


def test_baseline_cli_runs_and_scores_without_model(tmp_path):
    dataset = tmp_path / "questions.jsonl"
    _dataset(dataset)
    run_dir, score_dir = tmp_path / "run", tmp_path / "score"
    cli = [sys.executable, "-m", "experiments.cli"]
    root = Path(__file__).resolve().parents[2]
    subprocess.run([*cli, "admission", "--dataset", str(dataset), "--output", str(run_dir),
                    "--arms", "always_retrieve"], cwd=root, check=True)
    subprocess.run([*cli, "score-admission", "--dataset", str(dataset), "--run", str(run_dir),
                    "--output", str(score_dir)], cwd=root, check=True)
    rows = _read_rows(run_dir)
    assert len(rows) == 4
    assert all(row["model_result_source"] == "not_needed" and row["attempted_calls"] == 0 for row in rows)
    metrics = json.loads((score_dir / "coverage.json").read_text(encoding="utf-8"))["arms"]["always_retrieve"]
    assert metrics["unsafe_direct_rate"] is None


def test_gate_only_runner_never_constructs_retriever(tmp_path, monkeypatch):
    dataset = tmp_path / "questions.jsonl"
    _dataset(dataset)

    def fail_retriever(*_args, **_kwargs):
        raise AssertionError("Admission experiment must not construct a retriever")

    monkeypatch.setattr(retrieval, "Retriever", fail_retriever)
    out = tmp_path / "run"
    args = Namespace(dataset=dataset, output=out, arms="always_retrieve", model=None)
    admission_experiment.run(args)
    rows = [json.loads(line) for line in (out / "rows.jsonl").read_text(encoding="utf-8").splitlines()]
    assert len(rows) == 4
    assert all("predicted_route" not in row and "candidates" not in row for row in rows)
    assert all("direct_gold" not in row for row in rows)


def test_run_and_score_keep_complete_slots_and_count_failures(tmp_path):
    dataset = tmp_path / "questions.jsonl"
    _dataset(dataset)
    model_factory = lambda _name: FakeModel({"status": "transport_error", "attempted_calls": 1})
    run_dir = tmp_path / "run"
    admission_experiment.run(
        Namespace(dataset=dataset, output=run_dir, arms="llm_project_independence", model="fake"),
        model_factory=model_factory,
    )
    score_dir = tmp_path / "score"
    admission_experiment.score(Namespace(dataset=dataset, run=run_dir, output=score_dir))
    result = json.loads((score_dir / "coverage.json").read_text(encoding="utf-8"))["arms"]["llm_project_independence"]
    assert result["questions"] == 4
    assert result["gate_failures"] == 4
    assert result["missed_retrieval_rate"] == 0.0
    assert result["generic_pass_rate"] == 0.0


def test_score_reports_paired_changes_and_model_stats(tmp_path, monkeypatch):
    dataset = tmp_path / "questions.jsonl"
    questions = _dataset(dataset)
    find_veto = direct._find_veto

    def veto_with_one_false_positive(question):
        return "synthetic_false_positive" if question == questions[0]["question"] else find_veto(question)

    monkeypatch.setattr(direct, "_find_veto", veto_with_one_false_positive)
    model = FakeModel({"status": "ok", "value": {"grade": "INDEPENDENT"}})
    run_dir, score_dir = tmp_path / "run", tmp_path / "score"
    admission_experiment.run(Namespace(dataset=dataset, output=run_dir, arms="all", model="fake"), lambda _: model)
    admission_experiment.score(Namespace(dataset=dataset, run=run_dir, output=score_dir))
    report = json.loads((score_dir / "coverage.json").read_text(encoding="utf-8"))

    assert report["experiment"] == "direct-admission-v2"
    baseline = report["arms"]["always_retrieve"]
    llm = report["arms"]["llm_project_independence"]
    hybrid = report["arms"]["conservative_hybrid"]
    assert baseline["unsafe_direct_rate"] is None
    assert baseline["generic_pass_rate"] == baseline["missed_retrieval_rate"] == 0
    assert llm["grade_counts"] == {"INDEPENDENT": 4, "DEPENDENT": 0, "UNCERTAIN": 0}
    assert llm["attempted_calls"] == 4
    assert (hybrid["tp"], hybrid["fp"], hybrid["fn"], hybrid["tn"]) == (1, 1, 1, 1)
    assert hybrid["generic_pass_rate"] == hybrid["missed_retrieval_rate"] == hybrid["unsafe_direct_rate"] == 0.5
    assert hybrid["veto_counts"] == {"anchored_project_fact": 1, "synthetic_false_positive": 1}
    assert hybrid["attempted_calls"] == hybrid["gate_failures"] == 0
    assert report["paired_veto"]["blocked_false_admissions"] == {"count": 1, "qids": ["Q2"]}
    assert report["paired_veto"]["blocked_correct_admissions"] == {"count": 1, "qids": ["Q1"]}


@pytest.mark.parametrize(
    ("corruption", "message"),
    [("missing", "question/arm slots"), ("duplicate", "question/arm slots"),
     ("invalid_prediction", "direct_admitted must be boolean"),
     ("inconsistent_prediction", "retrieval_triggered must complement direct_admitted")],
)
def test_score_rejects_incomplete_or_invalid_rows(tmp_path, corruption, message):
    dataset = tmp_path / "questions.jsonl"
    _dataset(dataset)
    run_dir = tmp_path / "run"
    admission_experiment.run(Namespace(dataset=dataset, output=run_dir, arms="always_retrieve", model=None))
    rows = _read_rows(run_dir)
    if corruption == "missing":
        rows.pop()
    elif corruption == "duplicate":
        rows[1] = rows[0]
    elif corruption == "invalid_prediction":
        rows[0]["direct_admitted"] = "false"
    else:
        rows[0]["retrieval_triggered"] = False
    (run_dir / "rows.jsonl").write_text("\n".join(map(json.dumps, rows)), encoding="utf-8")
    output = tmp_path / "score"
    with pytest.raises(ValueError, match=message):
        admission_experiment.score(Namespace(dataset=dataset, run=run_dir, output=output))
    assert not output.exists()


def test_v1_outputs_still_score_without_v2_fields(tmp_path):
    dataset = tmp_path / "questions.jsonl"
    questions = _dataset(dataset)
    run_dir = tmp_path / "v1"
    run_dir.mkdir()
    arms = ["rule_allowlist"]
    config = {"experiment": "direct-admission-v1", "arms": arms,
              "dataset_sha256": sha256(dataset.read_bytes()).hexdigest()}
    (run_dir / "config.json").write_text(json.dumps(config), encoding="utf-8")
    (run_dir / "arms.json").write_text(json.dumps({"arms": arms}), encoding="utf-8")
    rows = [{"qid": row["qid"], "arm": arms[0], "direct_admitted": row["qid"] == "Q1", "status": "ok"}
            for row in questions]
    (run_dir / "rows.jsonl").write_text("\n".join(map(json.dumps, rows)), encoding="utf-8")
    output = tmp_path / "score"
    admission_experiment.score(Namespace(dataset=dataset, run=run_dir, output=output))
    report = json.loads((output / "coverage.json").read_text(encoding="utf-8"))
    assert "paired_veto" not in report
    metrics = report["arms"]["rule_allowlist"]
    assert metrics["generic_pass_rate"] == 0.5
    assert "grade_counts" not in metrics


def test_scoring_rejects_dataset_content_changed_after_run(tmp_path):
    dataset = tmp_path / "questions.jsonl"
    _dataset(dataset)
    run_dir = tmp_path / "run-hash"
    admission_experiment.run(
        Namespace(dataset=dataset, output=run_dir, arms="always_retrieve", model=None)
    )
    changed_dataset = tmp_path / "changed.jsonl"
    changed_dataset.write_text(dataset.read_text(encoding="utf-8") + "\n", encoding="utf-8")
    with pytest.raises(ValueError, match="contents do not match"):
        admission_experiment.score(
            Namespace(dataset=changed_dataset, run=run_dir, output=tmp_path / "bad-score")
        )


def test_model_initialization_failure_fails_closed_and_is_scored(tmp_path):
    dataset = tmp_path / "questions.jsonl"
    _dataset(dataset)

    def fail_init(_name):
        raise RuntimeError("model unavailable")

    run_dir = tmp_path / "run-init-fail"
    admission_experiment.run(
        Namespace(dataset=dataset, output=run_dir, arms="llm_project_independence", model="missing"),
        model_factory=fail_init,
    )
    score_dir = tmp_path / "score-init-fail"
    admission_experiment.score(Namespace(dataset=dataset, run=run_dir, output=score_dir))
    result = json.loads((score_dir / "coverage.json").read_text(encoding="utf-8"))["arms"]["llm_project_independence"]
    assert result["gate_failures"] == 4
    assert result["gate_failure_rate"] == 1.0
    rows = [json.loads(line) for line in (run_dir / "rows.jsonl").read_text(encoding="utf-8").splitlines()]
    assert all(row["direct_admitted"] is False and row["status"] == "model_init_error" for row in rows)


def test_duplicate_question_ids_are_rejected(tmp_path):
    path = tmp_path / "questions.jsonl"
    row = {"qid": "Q1", "question": "问题", "direct_gold": False}
    path.write_text(json.dumps(row) + "\n" + json.dumps(row) + "\n", encoding="utf-8")
    with pytest.raises(ValueError, match="duplicate qid"):
        admission_experiment._load_jsonl(path)
