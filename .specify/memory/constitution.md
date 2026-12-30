# Firmware Evidence Experiments Constitution

**Version 2.0.0:** The project now evaluates an offline research method rather than providing a hosted platform. The platform compatibility and deployment requirements no longer apply.

1. Source routing, condition-level verification, and stopping are separate research decisions. Shared code is limited to evidence records, snapshot loading, retrieval, model transport, and experiment I/O.
2. Run on explicit, versioned, checksum-checked snapshots. Preserve source roles and stable coordinates. Do not execute imported firmware or send corpus material to remote models. Any parser fallback must be visible.
3. Freeze inputs and budgets before comparing arms. Only the scoring path may consume gold. Treat coordinate coverage, structural citation eligibility, and human semantic judgment as separate measurements.
4. Record incomplete and failed attempts; do not silently change denominators. Never infer that material does not exist from a spent budget or an unproductive search.
5. Run `python -m pytest -q` and `python -m ruff check backend tests/research`. Synthetic tests do not establish real-data quality. State which comparisons, datasets, and checks actually ran.

Current interfaces and protocols are in [README.md](../../README.md) and [experiments/](../../experiments/).
