from __future__ import annotations

from pathlib import Path

import yaml

from backend.app.plugins.legal_lease_risk.pack import LegalLeaseRiskPack


def test_legal_pack_manifest_and_rules():
    manifest_path = (
        Path(__file__).resolve().parents[2]
        / "backend"
        / "app"
        / "plugins"
        / "legal_lease_risk"
        / "manifest.yaml"
    )
    manifest = yaml.safe_load(manifest_path.read_text(encoding="utf-8"))
    assert manifest["name"] == "legal_lease_risk"
    assert manifest["contract_version"] == "1.0"

    result = LegalLeaseRiskPack().scan("第一条 押金为三个月租金。\n\n第二条 押金不予退还。")
    assert result["overall_risk"] == "高"
    assert result["high_count"] >= 2
