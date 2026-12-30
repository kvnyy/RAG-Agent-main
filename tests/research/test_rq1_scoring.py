import json
from argparse import Namespace

import pytest

from backend import cli
from backend.rq1_dataset import build


def _run_rq1(tmp_path, snapshot_dir, authoring_file):
	source_root, _ = snapshot_dir
	frozen = tmp_path / "frozen"
	build(source_root, authoring_file, frozen)
	args = Namespace(stage="routing", snapshot_root=frozen / "snapshot",
		manifest=frozen / "manifest.json", questions=frozen / "questions.json",
		output=tmp_path / "run", k=5, arms="rq1")
	cli.run(args)
	return frozen, tmp_path / "run"


def _score(tmp_path, frozen, run):
	args = Namespace(run=run, gold=frozen / "gold.json", output=tmp_path / "score")
	cli.score(args)
	return json.loads((tmp_path / "score" / "coverage.json").read_text(encoding="utf-8"))


def test_routing_run_is_sealed_and_slots_complete(tmp_path, snapshot_dir, authoring_file):
	_frozen, run = _run_rq1(tmp_path, snapshot_dir, authoring_file)
	meta = json.loads((run / "config.json").read_text(encoding="utf-8"))
	assert tuple(meta["arms"]) == ("fixed_single_round", "heuristic_routed",
		"adaptive_rag_3way", "rowen_trigger")
	rows = [json.loads(line) for line in
		(run / "rows.jsonl").read_text(encoding="utf-8").splitlines()]
	assert len(rows) ==3 *4
	assert all(row["retrieval_rounds"] in (0,1) for row in rows)
	assert all("predicted_route" in row for row in rows)


def test_score_reports_core_metrics(tmp_path, snapshot_dir, authoring_file):
	frozen, run = _run_rq1(tmp_path, snapshot_dir, authoring_file)
	coverage = _score(tmp_path, frozen, run)
	arms = coverage["arms"]
	assert coverage["kind"] == "coordinate_coverage_not_semantic_accuracy"
	assert arms["rowen_trigger"]["routing_macro_f1"] is None
	assert arms["fixed_single_round"]["routing_macro_f1"] is not None
	assert arms["adaptive_rag_3way"]["routing_confusion_matrix"] is not None
	assert arms["adaptive_rag_3way"]["first_round_single_hop_recall_at_k"] is not None
	assert arms["adaptive_rag_3way"]["first_round_multi_hop_recall_at_k"] is not None
	assert arms["adaptive_rag_3way"]["required_source_recall"] is not None


def test_score_rejects_mismatched_gold(tmp_path, snapshot_dir, authoring_file):
	frozen, run = _run_rq1(tmp_path, snapshot_dir, authoring_file)
	gold = json.loads((frozen / "gold.json").read_text(encoding="utf-8"))
	gold["questions_sha256"] = "0" *64
	bad = tmp_path / "bad-gold.json"
	bad.write_text(json.dumps(gold, ensure_ascii=False), encoding="utf-8")
	with pytest.raises(ValueError, match="Gold must correspond"):
		cli.score(Namespace(run=run, gold=bad, output=tmp_path / "score-bad"))


def test_macro_f1_matches_hand_computed_value():
	pairs = [("direct", "direct"), ("single_hop", "single_hop"),
		("multi_hop", "single_hop")]
	macro, per_class, confusion = cli._macro_f1(pairs)
	assert per_class["direct"]["f1"] ==1.0
	assert per_class["single_hop"]["f1"] == pytest.approx(0.6667, abs=1e-4)
	assert per_class["multi_hop"]["f1"] ==0.0
	assert macro == pytest.approx((1.0 +0.6667) /3, abs=1e-3)
	assert confusion["multi_hop"]["single_hop"] ==1


def test_binary_f1_and_missed_rate():
	stats = cli._binary_f1([(True, True), (True, False), (False, True), (False, False)])
	assert stats["tp"] ==1 and stats["fn"] ==1 and stats["fp"] ==1 and stats["tn"] ==1
	assert stats["precision"] == pytest.approx(0.5)
	assert stats["recall"] == pytest.approx(0.5)
