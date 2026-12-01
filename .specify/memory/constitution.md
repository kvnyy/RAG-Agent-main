<!--
Sync Impact Report
- Version change: none -> 1.0.0
- Modified principles: initial adoption from existing repository guidance
- Added sections: Core Principles; Technical and Security Constraints;
  Development Workflow and Quality Gates; Governance
- Removed sections: none
- Follow-up TODOs: none
-->
# RAG-Agent-main Constitution

## Core Principles

### I. Layered Architecture and Compatibility

The current platform MUST remain in `backend/app/` and `frontend-react/`; the legacy
implementation in `backend/src/` remains only for compatible `/chat` and `/ask` endpoints.
Domain code MUST NOT import framework or infrastructure modules, and application code MUST
NOT depend on infrastructure or API modules. Existing public API behavior and authorization
semantics MUST remain compatible unless a specification explicitly defines and reviews a
migration.

### II. Evidence, Isolation, and Configuration Integrity

Retrieval and generation MUST respect the authorized workspace, user, knowledge-base, document,
and index scope. Answers MUST NOT present unsupported retrieval content as evidence. Index
versions and configuration snapshots MUST remain reproducible; embedding model and dimension
changes MUST use a compatible rebuilt index rather than silently querying incompatible vectors.
Fallbacks that change retrieval, ranking, or generation behavior MUST be explicit and visible in
runtime traces.

### III. Change-Focused Automated Verification

Every behavioral change MUST include focused tests for affected success paths and applicable
failure and authorization paths. External models and services MUST be isolated with fakes or
mocks in platform tests. Existing tests MUST NOT be weakened or removed merely to accommodate
a new implementation. A claimed completion MUST report the checks actually run and any check
that could not run.

### IV. Explicit Contracts and Typed Interfaces

Python code MUST use the repository's type hints and naming conventions. TypeScript MUST remain
strict, use explicit API types, and avoid `any` unless a narrowly justified boundary requires it.
API schema, event payload, configuration, and persisted-model changes MUST be reviewed for
backward compatibility and documented when consumers or migrations are affected.

### V. Simple, Observable, and Reviewable Changes

Changes MUST stay scoped to the requested outcome and reuse established modules and patterns.
New complexity requires a concrete justification. Runtime workflows MUST expose actionable
errors and sufficient trace information to diagnose routing, retrieval, and generation behavior.
Commits and pull requests MUST explain behavior, verification, migrations or configuration
changes, and include UI evidence when relevant.

## Technical and Security Constraints

Python MUST remain >=3.11 and <3.13, with four-space indentation and Ruff E, F, I, and B rules
at a 110-character line limit. React code MUST follow the existing two-space style and component
and function naming conventions. Current platform tests belong in `tests/platform/`; legacy
behavior remains covered by the root-level legacy tests.

Credentials, `.env` files, API keys, generated databases, WAL files, and runtime indexes MUST NOT
be committed. `AUTH_MODE=dev` is limited to local development. New environment variables MUST
be documented, and production secrets MUST use the established configuration and encryption
mechanisms.

## Development Workflow and Quality Gates

Each feature follows the Spec Kit sequence: specification, clarification when needed,
implementation plan, task breakdown, consistency analysis, implementation, and convergence.
Specifications MUST identify user outcomes, compatibility boundaries, authorization behavior,
and acceptance criteria before implementation.

Relevant changes MUST run the applicable repository checks:

```powershell
python -m pytest
python -m ruff check backend\app tests\platform scripts\migrate_legal_pack.py --config backend\pyproject.toml
lint-imports backend\pyproject.toml
cd frontend-react
pnpm test
pnpm build
```

A missing test suite MUST be reported rather than represented as a passing test run. Database
changes MUST identify migration and rollback implications. Runtime model, embedding, retrieval,
and workflow configuration changes MUST be recorded with the verification evidence.

## Governance

This constitution governs new Spec Kit specifications, plans, task lists, implementation reviews,
and convergence reports alongside `AGENTS.md`. Amendments require a documented rationale, a
semantic version change, and review of affected templates and development practices. MAJOR
versions cover incompatible governance changes, MINOR versions add or materially expand
principles, and PATCH versions clarify existing rules.

Every specification and implementation review MUST check compliance with these principles.
Deviations MUST be explicit, justified, and recorded in the relevant feature artifacts; silent
deviation is not permitted. Runtime development guidance remains in `AGENTS.md`, while this file
records project-wide governance.

**Version**: 1.0.0 | **Ratified**: 2026-12-01 | **Last Amended**: 2026-12-01
