import json
from hashlib import sha256

import pytest
from conftest import authoring_payload

from backend.rq1_dataset import build


def test_build_writes_one_dataset_file(tmp_path, snapshot_dir, authoring_file):
	source_root, _ = snapshot_dir
	output = tmp_path / "woniu-v1"
	summary = build(source_root, authoring_file, output)
	assert summary["questions"] ==3
	assert summary["routes"] == {"direct":1, "multi_hop":1, "single_hop":1}
	assert summary["snapshot"] == "authoring"
	data = json.loads((output / "dataset.json").read_text(encoding="utf-8"))
	assert set(data) == {"snapshot", "source_root", "files", "questions", "gold", "questions_sha256"}
	assert all(set(row) == {"qid", "question"} for row in data["questions"])
	assert {row["route_gold"] for row in data["gold"]} == {"direct", "multi_hop", "single_hop"}


def test_questions_sha_matches_questions_bytes(tmp_path, snapshot_dir, authoring_file):
	source_root, _ = snapshot_dir
	output = tmp_path / "woniu-v1"
	build(source_root, authoring_file, output)
	data = json.loads((output / "dataset.json").read_text(encoding="utf-8"))
	expected = sha256((json.dumps(data["questions"], ensure_ascii=False, indent=2) + "\n").encode("utf-8")).hexdigest()
	assert data["questions_sha256"] == expected


def test_rejects_unsupported_format(tmp_path, snapshot_dir, authoring_file):
	source_root, _ = snapshot_dir
	payload = authoring_payload()
	payload["sources"].append({
		"id": "XLS1", "path": "docs/profile.xlsx", "role": "protocol",
		"format": "xlsx", "revision": "1",
	})
	authoring_file.write_text(json.dumps(payload, ensure_ascii=False), encoding="utf-8")
	with pytest.raises(ValueError, match="Unsupported source format"):
		build(source_root, authoring_file, tmp_path / "woniu-v1")


def test_rejects_gold_coordinate_outside_corpus(tmp_path, snapshot_dir, authoring_file):
	source_root, _ = snapshot_dir
	payload = authoring_payload()
	payload["questions"][1]["groups"] = [[
		{"source_id": "SRC1", "unit": "line", "start":900, "end":950}
	]]
	authoring_file.write_text(json.dumps(payload, ensure_ascii=False), encoding="utf-8")
	with pytest.raises(ValueError, match="not covered by corpus"):
		build(source_root, authoring_file, tmp_path / "woniu-v1")


def test_rejects_direct_with_evidence(tmp_path, snapshot_dir, authoring_file):
	source_root, _ = snapshot_dir
	payload = authoring_payload()
	payload["questions"][0]["roles"] = ["code"]
	authoring_file.write_text(json.dumps(payload, ensure_ascii=False), encoding="utf-8")
	with pytest.raises(ValueError, match="direct questions cannot require"):
		build(source_root, authoring_file, tmp_path / "woniu-v1")


def test_rejects_duplicate_qid(tmp_path, snapshot_dir, authoring_file):
	source_root, _ = snapshot_dir
	payload = authoring_payload()
	payload["questions"][1]["qid"] = payload["questions"][0]["qid"]
	authoring_file.write_text(json.dumps(payload, ensure_ascii=False), encoding="utf-8")
	with pytest.raises(ValueError, match="Duplicate RQ1 qid"):
		build(source_root, authoring_file, tmp_path / "woniu-v1")
