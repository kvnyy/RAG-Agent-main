import json
from hashlib import sha256

import pytest
from conftest import authoring_payload

from backend.rq1_dataset import build


def test_build_writes_separated_questions_and_gold(tmp_path, snapshot_dir, authoring_file):
	source_root, _ = snapshot_dir
	output = tmp_path / "frozen"
	summary = build(source_root, authoring_file, output)
	assert summary["questions"] ==3
	assert summary["routes"] == {"direct":1, "multi_hop":1, "single_hop":1}
	assert summary["required_roles"] == {"code":2, "requirement":1}
	questions = json.loads((output / "questions.json").read_text(encoding="utf-8"))
	assert all(set(row) == {"qid", "question"} for row in questions)
	gold = json.loads((output / "gold.json").read_text(encoding="utf-8"))
	assert gold["snapshot"] == "synthetic-rq1-v1-builder"
	assert {row["route_gold"] for row in gold["questions"]} == {
		"direct", "multi_hop", "single_hop"}
	assert gold["questions"][0]["needs_retrieval"] is False
	assert gold["questions"][1]["needs_retrieval"] is True


def test_gold_binds_to_questions_bytes(tmp_path, snapshot_dir, authoring_file):
	source_root, _ = snapshot_dir
	output = tmp_path / "frozen"
	build(source_root, authoring_file, output)
	gold = json.loads((output / "gold.json").read_text(encoding="utf-8"))
	expected = sha256((output / "questions.json").read_bytes()).hexdigest()
	assert gold["questions_sha256"] == expected


def test_rejects_excluded_source(tmp_path, snapshot_dir, authoring_file):
	source_root, _ = snapshot_dir
	payload = authoring_payload()
	payload["sources"].append({
		"id": "GEN1", "path": "04_Candidate_AI/generated.c", "role": "code",
		"format": "c", "revision": "1",
	})
	authoring_file.write_text(json.dumps(payload, ensure_ascii=False), encoding="utf-8")
	with pytest.raises(ValueError, match="Excluded source"):
		build(source_root, authoring_file, tmp_path / "frozen")


def test_rejects_unsupported_format(tmp_path, snapshot_dir, authoring_file):
	source_root, _ = snapshot_dir
	payload = authoring_payload()
	payload["sources"].append({
		"id": "XLS1", "path": "docs/profile.xlsx", "role": "protocol",
		"format": "xlsx", "revision": "1",
	})
	authoring_file.write_text(json.dumps(payload, ensure_ascii=False), encoding="utf-8")
	with pytest.raises(ValueError, match="Unsupported RQ1 source format"):
		build(source_root, authoring_file, tmp_path / "frozen")


def test_rejects_multi_hop_without_rationale(tmp_path, snapshot_dir, authoring_file):
	source_root, _ = snapshot_dir
	payload = authoring_payload()
	payload["questions"][2]["hop_rationale"] = ""
	authoring_file.write_text(json.dumps(payload, ensure_ascii=False), encoding="utf-8")
	with pytest.raises(ValueError, match="hop_rationale"):
		build(source_root, authoring_file, tmp_path / "frozen")


def test_rejects_gold_coordinate_outside_corpus(tmp_path, snapshot_dir, authoring_file):
	source_root, _ = snapshot_dir
	payload = authoring_payload()
	payload["questions"][1]["groups"] = [[
		{"source_id": "SRC1", "unit": "line", "start":900, "end":950}
	]]
	authoring_file.write_text(json.dumps(payload, ensure_ascii=False), encoding="utf-8")
	with pytest.raises(ValueError, match="not covered by frozen corpus"):
		build(source_root, authoring_file, tmp_path / "frozen")


def test_rejects_direct_with_evidence(tmp_path, snapshot_dir, authoring_file):
	source_root, _ = snapshot_dir
	payload = authoring_payload()
	payload["questions"][0]["roles"] = ["code"]
	authoring_file.write_text(json.dumps(payload, ensure_ascii=False), encoding="utf-8")
	with pytest.raises(ValueError, match="direct questions cannot require"):
		build(source_root, authoring_file, tmp_path / "frozen")


def test_rejects_duplicate_qid(tmp_path, snapshot_dir, authoring_file):
	source_root, _ = snapshot_dir
	payload = authoring_payload()
	payload["questions"][1]["qid"] = payload["questions"][0]["qid"]
	authoring_file.write_text(json.dumps(payload, ensure_ascii=False), encoding="utf-8")
	with pytest.raises(ValueError, match="Duplicate RQ1 qid"):
		build(source_root, authoring_file, tmp_path / "frozen")
