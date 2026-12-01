# Implementation Plan: MG-485 Provider budget ledger

**Branch**: `worktree-agent-afb2dbbf6867cc385` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add a durable provider budget ledger to the Qt-free workspace module. Migration `0002_provider_budget.sql` (pinned,
user_version 2) adds `provider_budgets` (session and role budgets) and `provider_attempts`. The storage port gains
typed records and reads/writes for both tables (in-memory store and SQLite adapter). `ProviderBudgetLedger`
(`include/midigenesis/workspace/provider_budget.h`) admits a reservation inside one write transaction (reads charges
and open reservations, checks the role and session limits, inserts the attempt), settles attempts by the charging
rules and recovers interrupted attempts as uncertain. `ProviderBudgetPort` abstracts where the ledger runs:
`QueuedBudgetPort` submits each operation to the MG-324 writer queue and waits for its future (the serialization
point); `DirectBudgetPort` runs on a caller-owned store. `PersistentBudgetProvider` is a ModelProvider decorator that
reserves before forwarding, marks dispatch, and settles from the response. The MG-482 factory gains an optional
`persistentBudget` binding that inserts the decorator (layer `persistent_budget`) directly under the MG-176 budget.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX
**Primary Dependencies**: mg_core workspace (store, ids, writer queue), mg_core ai (ModelProvider, estimateInputTokensUpperBound, PriceTable/estimateCost); mg_workspace_qt (SQLite); mg_qtsupport (factory)
**Storage**: workspace database, new migration 0002 (STRICT tables, RESTRICT foreign keys, bounded columns)
**Testing**: `core.provider_budget_standalone` (in-memory, all presets incl. core-only), `test_provider_budget_sqlite` (QtTest, real files, restart, two store handles), updated schema checks (core + Python oracles), `test_provider_factory` (layer + refusal sends nothing)
**Constraints**: no Qt/network in core; persistence only through the store port on the writer thread (no direct DB from GUI); no real provider calls
**Scale/Scope**: thousands of attempts per session; totals computed per operation from stored rows

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass: MSVC/CMake presets only |
| II Qt-free, offline core | Pass: ledger, port and decorator in mg_core; SQLite only in mg_workspace_qt; no network |
| III Safe optional integrations | Pass: decorator optional; refusal fails closed; no automatic retry or fallback |
| V Test-first | Pass: red build recorded before implementation |
| VI Honest quality | Pass: unknown cost stays unknown; uncertainty is recorded, never hidden; mocks only |
| VII Privacy | Pass: labels/codes only; no prompts, keys, e-mail or paths in rows |
| Studio 2.0 durable composition | Pass: commit attempt + reservation before dispatch (section 5 step 1); restart retains usage |

Post-design re-check: pass.

## Thread and transaction rules

- Every ledger operation is one store write transaction (`reserve`, `markDispatched`, `settle`, `recover`, budget
  creation) or one read snapshot (`usage`, `attempts`). In the studio the transactions run as writer-queue jobs, so
  they are serialized with every other workspace mutation; a second store handle on the same file is serialized by the
  store's exclusive write transaction (SQLite BEGIN IMMEDIATE, S376).
- The network call happens outside any transaction, between `markDispatched` and `settle`.
- The decorator never calls the inner provider unless `reserve` and `markDispatched` both committed.

## Project Structure

```text
src/workspace/schema/0002_provider_budget.sql      (new, pinned)
cmake/MidiGenesisWorkspaceSchema.cmake             (embed 0002)
include/midigenesis/workspace/schema.h, src/workspace/schema.cpp   (kSchemaVersion 2, migration list)
include/midigenesis/workspace/ids.h, src/workspace/ids.cpp         (IdKind Budget "bdg", ProviderAttempt "pat")
include/midigenesis/workspace/store.h, src/workspace/store.cpp     (records + port methods, memory store)
src/workspace_qt/sqlite_store.cpp                                  (SQL implementation)
include/midigenesis/workspace/provider_budget.h, src/workspace/provider_budget.cpp
include/midigenesis/qt/provider_factory.h, src/qt/provider_factory.cpp   (optional persistent_budget layer)
tests/core_standalone/provider_budget_check.cpp
tests/workspace_qt/test_provider_budget_sqlite.cpp
tests/core_standalone/workspace_schema_check.cpp, tests/scripts/test_workspace_schema.py,
tests/scripts/test_workspace_sqlite_oracle.py, tests/workspace_qt/test_workspace_sqlite.cpp (multi-migration)
tests/qt/test_provider_factory.cpp
docs/round3/research/mg-485-provider-budget-ledger.md, docs/guides/provider-operations.md
```

## Complexity Tracking

Two new id kinds rather than reusing `att_`: the MG-319 `attempts` table requires an orchestration task, which studio
entry points do not have; provider attempts stay separate and can later be linked to tasks.
