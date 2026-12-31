# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with this repository.

Run commands from the root with Python 3.12:

```bash
python -m pip install -r requirements.txt
python -m experiments.cli --help
python -m pytest -q
python -m ruff check backend experiments tests/research
```

Offline research code is isolated under `experiments/`; the production/application `backend/` package should not absorb experiment runners or routing algorithms. Shared research corpus/evidence/model/retrieval modules live in `experiments/common/`. The first currently runnable routing layer is `experiments/routing/layers/direct.py`, which admits only project-independent questions to the no-retrieval path. Its standalone `admission` experiment reads minimal JSONL labels and does not load a corpus or execute retrieval. Local Ollama is used only by model-based admission arms; tests inject fake models.

The previous complete RQ1 source/depth router, dataset builder, and dependent RQ2/RQ3 CLI stages have been removed from the active worktree. Verification and iteration algorithm modules remain under `experiments/verification/` and `experiments/iteration/`, but should not be described as runnable CLI stages until they are integrated with the new layered router. Do not use old result files or pilot scores as evidence for the new direct-admission protocol.
