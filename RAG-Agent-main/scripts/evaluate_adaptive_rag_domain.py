from __future__ import annotations

import argparse
import importlib
import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
if str(ROOT) not in sys.path:
    sys.path.insert(0, str(ROOT))

evaluation = importlib.import_module("backend.app.adaptive_rag.evaluation")
evaluate_domain_records = evaluation.evaluate_domain_records
paired_accuracy_comparison = evaluation.paired_accuracy_comparison


def main() -> None:
    parser = argparse.ArgumentParser(description="Evaluate vertical-domain AdaptiveRAG JSON records")
    parser.add_argument("inputs", nargs="+", type=Path)
    parser.add_argument("--compare-b", type=Path)
    parser.add_argument("--out", type=Path)
    parser.add_argument("--bootstrap", type=int, default=2000)
    parser.add_argument("--seed", type=int, default=42)
    args = parser.parse_args()
    records = []
    for path in args.inputs:
        payload = json.loads(path.read_text(encoding="utf-8"))
        records.extend(payload if isinstance(payload, list) else [payload])
    report: dict = {"evaluation": evaluate_domain_records(records)}
    if args.compare_b:
        payload_b = json.loads(args.compare_b.read_text(encoding="utf-8"))
        report["paired_comparison"] = paired_accuracy_comparison(
            records, payload_b, n_boot=args.bootstrap, seed=args.seed
        )
    rendered = json.dumps(report, ensure_ascii=False, indent=2)
    if args.out:
        args.out.parent.mkdir(parents=True, exist_ok=True)
        args.out.write_text(rendered, encoding="utf-8")
    print(rendered)


if __name__ == "__main__":
    main()
