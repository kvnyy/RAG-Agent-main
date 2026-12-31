"""Standalone first-layer direct-answer admission experiment CLI."""

from __future__ import annotations

import argparse
from pathlib import Path

from .common.model import ModelError
from .routing.admission_experiment import run as run_admission
from .routing.admission_experiment import score as score_admission
from .routing.layers import direct


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--version", action="version", version=direct.EXPERIMENT_VERSION)
    subs = cli.add_subparsers(dest="stage", required=True)

    run_parser = subs.add_parser("admission", help="Run the layer-1 direct-answer admission experiment")
    run_parser.add_argument("--dataset", type=Path, required=True, help="JSONL with qid/question/direct_gold")
    run_parser.add_argument("--output", type=Path, required=True)
    run_parser.add_argument("--arms", choices=("all", *direct.ARM_NAMES), default="all")
    run_parser.add_argument("--model", help="Installed local Ollama model for model-based admission arms")

    score_parser = subs.add_parser("score-admission", help="Score a layer-1 admission run")
    score_parser.add_argument("--run", type=Path, required=True)
    score_parser.add_argument("--dataset", type=Path, required=True)
    score_parser.add_argument("--output", type=Path, required=True)

    args = cli.parse_args()
    try:
        if args.stage == "admission":
            needs_model = args.arms == "all" or args.arms in direct.MODEL_ARMS
            if needs_model and not args.model:
                raise ValueError("--model is required for model-based admission arms")
        root = Path(__file__).resolve().parents[1]
        output = args.output.resolve()
        if output.is_relative_to(root) and (
            output == root / "data" or not output.is_relative_to(root / "data")
        ):
            raise ValueError("Use a new output directory under data/ or an external local directory")
        if args.stage == "admission":
            run_admission(args)
        else:
            score_admission(args)
    except (OSError, ValueError, KeyError, TypeError, AttributeError, ModelError) as exc:
        cli.exit(1, f"Experiment stopped ({type(exc).__name__})\n"
            if not isinstance(exc, ModelError) else f"Experiment stopped: {exc}\n")


if __name__ == "__main__":
    main()
