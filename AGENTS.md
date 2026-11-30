# Repository Guidelines

## Project Structure & Module Organization

- `backend/app/` contains the current FastAPI platform: `api/`, `application/`, `domain/`, `infrastructure/`, `adaptive_rag/`, `plugins/`, and `bootstrap/`. Preserve the dependency boundaries enforced by import-linter.
- `backend/src/` is the legacy LangGraph/RAG implementation retained for compatible `/chat` and `/ask` endpoints.
- `frontend-react/src/` contains the React UI, divided into `pages/`, `components/`, and `api/`.
- Current tests live in `tests/platform/`; root-level `tests/test_*.py` files cover legacy behavior. Use `scripts/` for maintenance and evaluation utilities, `docs/` for design references, and `deploy/` for Compose configuration. `data/` and `demo/` contain corpora, runtime data, and sample documents.

## Build, Test, and Development Commands

Run from the repository root unless noted:

```powershell
python -m pip install -r backend\requirements-dev.txt
python -m alembic -c backend\alembic.ini upgrade head
python -m uvicorn backend.app.main:app --reload --port 8000
```

These install development dependencies, migrate the local database, and start the API. For the UI:

```powershell
cd frontend-react
corepack enable
pnpm install
pnpm dev       # Vite development server
pnpm build     # TypeScript checks and production build
```

Use `docker compose --env-file .env -f deploy\compose.yaml up --build` for the full service stack.

## Coding Style & Naming Conventions

Python requires 3.11+ (below 3.13), four-space indentation, type hints, `snake_case` functions/modules, and `PascalCase` classes. Ruff enforces E, F, I, and B rules with a 110-character line limit. Keep domain code free of framework and infrastructure imports.

TypeScript is strict; match existing two-space indentation, use `PascalCase.tsx` for components and `camelCase` for functions. Prefer explicit API types over `any`.

## Testing Guidelines

Name Python tests `test_*.py` and test functions `test_*`. Isolate external models and services with fakes or mocks. No coverage threshold is configured, but cover changed success, failure, and authorization paths.

```powershell
python -m pytest
python -m ruff check backend\app tests\platform scripts\migrate_legal_pack.py --config backend\pyproject.toml
lint-imports backend\pyproject.toml
cd frontend-react; pnpm test; pnpm build
```

## Commit & Pull Request Guidelines

History is mixed (`feature:工作流可视化`, `add`); new commits should use concise `type: summary` messages, such as `fix: preserve workspace filters`. Keep changes scoped. PRs should explain behavior, link issues, list verification commands, include UI screenshots when relevant, and call out migrations or configuration changes.

## Security & Configuration

Never commit credentials, `.env`, API keys, or generated database/WAL files. Start from `.env.platform.example`; use `AUTH_MODE=dev` only locally and document any new environment variable.
