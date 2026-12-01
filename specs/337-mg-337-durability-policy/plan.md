# Implementation Plan: MG-337 Durability policy

**Branch**: `worktree-agent-a1c82768e324ac8e8` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Turn the MG-323 "set and read back" pragma behaviour into an explicit, recorded durability policy. A Qt-free policy in
`mg_core` (`include/midigenesis/workspace/durability.h`) classifies the effective modes (durable WAL, explicit
rollback-journal fallback, refused), detects UNC network paths, renders the `durability.verified` event payload and
provides a thread-safe `SaveTracker` (clean, pending, saving, saved, failed-sticky) that reaches "saved" only from a
successful commit result. `SqliteWorkspaceStore` applies the policy at open (new option `allowRollbackFallback`),
records one durability event per writable open in its own transaction, exposes the report, and gains a test-only
statement hook invoked before each statement of a write transaction (observe or inject a fault). `WriterQueue` can
drive a `SaveTracker` so queued mutations are "saving" while they run and "saved" only after the commit returned.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX
**Primary Dependencies**: mg_core (workspace), Qt6::Core + Qt6::Sql in mg_workspace_qt only
**Storage**: existing schema; no migration (events table holds the durability record)
**Testing**: `core.workspace_durability_standalone` (Qt-free policy + tracker + queue integration on the memory store),
`test_workspace_durability` (QtTest on real files: recorded modes, :memory: refusal, simulated WAL refusal with and
without fallback, UNC warning, statement hook at COMMIT, independent second connection), Python oracle extension
(`governance.workspace_sqlite_oracle` checks the durability event against Python's own pragma reads)
**Target Platform**: Windows x64
**Constraints**: no Qt in core headers; hook is test-only and defaults to none; no change to existing error codes
except a new `ws.store.durability` for an unusable journal mode
**Scale/Scope**: 1 core header + source, adapter changes, 1 core check, 1 Qt test, oracle extension

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass (MSVC/CMake presets) |
| II Qt-free, offline core | Pass: policy and tracker in mg_core without Qt, network or filesystem |
| III Modular integrations | Pass: adapter behind the MG-322 port; GUI untouched (shell features consume the tracker later) |
| IV Bounded input | Pass: event payload bounded (< 16 KiB, schema CHECK) |
| V Test-first | Pass: red-phase build logged before implementation |
| VI Honest claims | Pass: process-level evidence only; no power-cut claim (S368, S552, S551) |
| VII Privacy | Pass: the event stores modes and warning codes, never the path |
| Studio 2.0 durable composition | Pass: saved status only after commit; sticky failure pauses billable work |

Post-design re-check: pass.

## Design

### Policy (core)
- `assessDurability(EffectiveModes, DurabilityRequest)`: read-only → `Durable` if WAL else `ReadOnly` reporting
  class (never refuses on mode since nothing is written); writable: `synchronous < 2` or foreign keys off → Refused
  (`ws.store.pragma`); journal `wal` → Durable; journal `delete` and `allowRollbackFallback` → Fallback; else Refused
  (`ws.store.durability`).
- `isNetworkPath(path)`: `\\server\...`, `//server/...`, `\\?\UNC\...` → true; `\\?\C:\`, `\\.\` → false.
- Payload JSON keys: `actor`, `class`, `engine`, `foreign_keys`, `journal_mode`, `synchronous`, `warnings`.

### Adapter open sequence (thread of the caller, outside transactions)
1. Existing identity checks. 2. Writable: `PRAGMA journal_mode = WAL` (skipped when the test option
`simulateWalUnavailableForTest` is set); if effective mode is not `wal` and the fallback was chosen,
`PRAGMA journal_mode = DELETE`. 3. synchronous FULL, foreign_keys ON. 4. Read back all; assess; refuse per policy.
5. Migrations (unchanged). 6. Writable: read the latest `durability.verified` payload; if it differs (or is absent): `BEGIN IMMEDIATE`, insert the
event (system actor, no subject), `COMMIT`; failure fails the open. Identical payload: no write (convergence T022).

### Statement hook (test-only)
`SqliteWorkspaceStore::setStatementHookForTest(StatementHook)`; called with `{index, sql}` before every statement
executed while a write transaction is open, including the final `COMMIT` (index 1-based per transaction, `BEGIN` not
counted, `ROLLBACK` never hooked). Returning an `Error` skips the statement and reports that error (as an I/O fault),
which the transaction turns into a rollback.

### Save tracker and queue
`SaveTracker` (mutex-protected): `markPending()`, `beginSave()`, `finish(const Result<CommitResult>&)` or
`committed(token)`/`failed(error)`; `view()`; `criticalPersistenceAvailable()`. `WriterQueue::setSaveTracker(tracker*)`:
commit/restore jobs call `beginSave()` when they start on the writer thread and `finish()` after the service returned.

## Project Structure

```text
include/midigenesis/workspace/durability.h       (new)
src/workspace/durability.cpp                     (new)
include/midigenesis/workspace/writer_queue.h     (setSaveTracker)
src/workspace/writer_queue.cpp
include/midigenesis/workspace_qt/sqlite_store.h  (options, report, hook)
src/workspace_qt/sqlite_store.cpp
tests/core_standalone/workspace_durability_check.cpp   (new)
tests/workspace_qt/test_workspace_durability.cpp       (new)
tests/scripts/test_workspace_sqlite_oracle.py          (durability event check)
tests/CMakeLists.txt
docs/round3/research/mg-337-durability-policy.md, docs/research/sources.json, source-register.md (S550-S552)
```

## Complexity Tracking

The rollback fallback cannot be produced by a real local NTFS file (WAL always works there), so a test-only option
simulates the WAL refusal; the in-memory target gives an unsimulated refusal.
