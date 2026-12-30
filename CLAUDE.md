# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

Run commands from the root with Python 3.12:

```bash
python -m pip install -r requirements.txt
python -m backend.cli --help
python -m pytest -q
python -m pytest -q tests/research/test_iteration.py::test_targeted_lookup_uses_an_anchored_symbol
python -m ruff check backend tests/research
```

The repository is an offline research CLI for [方法.md](方法.md), not a web platform. [corpus.py](backend/corpus.py) reads hash-checked allowlisted files into coordinate-bearing evidence; [retrieval.py](backend/retrieval.py) provides the shared BM25 ranking. [routing.py](backend/routing.py), [verification.py](backend/verification.py), and [iteration.py](backend/iteration.py) implement the three distinct decisions. The [experiment protocols](experiments/) define matched comparisons, budgets and denominators. Tree-sitter C is optional; fallbacks are counted in the run metadata and must be held fixed across compared runs.

[cli.py](backend/cli.py) writes every question/arm slot before sealing the run. Only the separate `score` subcommand reads gold. Coordinate coverage, mechanical citation checks, semantic review and transport/model failures are different outcomes. The CLI uses local Ollama only for model-based arms; tests inject a fake model and synthetic corpus. Do not use old result files as evidence for the new protocols.
