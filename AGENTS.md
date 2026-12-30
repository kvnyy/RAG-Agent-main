# Repository Guidelines

This repository is an offline experiment CLI for the firmware evidence method in [方法.md](方法.md). Start with the commands in [README.md](README.md) and the three protocols in [experiments/](experiments/).

- Keep source routing, claim verification, and iterative stopping as separate decisions. Share snapshot records and retrieval plumbing; do not couple those decisions to the CLI or model transport.
- Preserve version, source role and physical coordinates on every evidence record. Do not execute imported firmware. New input formats require explicit manifest support and synthetic tests.
- Freeze the corpus, question IDs, candidates or budgets, and model settings as required by the comparison. Only the scoring command reads gold. Locator checks do not establish semantic support; do not turn missing judgments into scores.
- Run `python -m pytest -q` and `python -m ruff check backend tests/research` from the root. Tests use synthetic fixtures and fake models.
