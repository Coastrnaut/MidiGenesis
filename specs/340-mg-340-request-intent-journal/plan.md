# Implementation Plan: MG-340 Request intent journal

**Branch**: `worktree-agent-a1c82768e324ac8e8` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add migration 0005 (`request_journal` table keyed by attempt id) through the pinned-hash migration mechanism, make the
adapter apply and verify migrations by version (so the lead can merge the provider-budget migrations 0002-0004), add
journal entries to the storage port (memory + SQLite), and extend the Qt-free `RequestJournal` with `recordIntent`,
`beginDispatch` (compare-and-set intent -> dispatched, committed before any send), a `dispatch` helper that calls a
sender only with a `DispatchPermit` obtained from a committed mark, and `budgetUsage`. A child process killed with
TerminateProcess after the intent, after the dispatch mark and after a stand-in send proves that reopening plus recovery
never sends and that a dispatched attempt is never dispatched again.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Python 3 (schema oracle)
**Primary Dependencies**: mg_core workspace (schema, store, journal, durability tracker); mg_workspace_qt
**Storage**: new migration `src/workspace/schema/0005_request_journal.sql`; `kSchemaVersion` 5
**Testing**: `core.workspace_intent_standalone` (memory: intent/dispatch/permit/budget/persistence/read-only);
`core.workspace_schema_standalone` + `governance.workspace_schema_oracle` (updated for {1,5}); `test_workspace_sqlite`
(upgrade v1 -> v5 in place); `test_workspace_crash` (three new kill points with a request log);
`governance.workspace_sqlite_oracle` (user_version 5, recorded migrations)
**Constraints**: 0001 untouched; migration independent of 0002-0004; no request bodies stored; no network

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Qt-free, offline core | Pass: journal and permit in mg_core; the stand-in sender writes a local file in tests only |
| III Modular | Pass: the provider factory is not modified here; the permit type is the integration point |
| IV Bounded input | Pass: digest 64 hex, reservation >= 0, CHECK constraints |
| V Test-first | Pass: red phase logged |
| VI Honest | Pass: exactly-once not claimed; process-kill evidence only |
| VII Privacy | Pass: digest only, no bodies/keys |
| Studio 2.0 | Pass: no automatic network on reopen; persistence failure pauses intents; budgets durable |

Post-design re-check: pass.

## Design

- Migration 0005: `request_journal(attempt_id PK FK attempts, billable 0/1, request_digest 64 hex, retry_of FK attempts
  NULL, dispatched_at NULL, response_state none|incomplete|complete DEFAULT none, resolution NULL|send|retry|abandon,
  resolved_by NULL|1..32, created_at, updated_at, CHECK retry_of <> attempt_id) STRICT` + `request_journal_retry` index;
  `PRAGMA user_version = 5`.
- Schema code: `migrations()` = {1 initial, 5 request_journal}; `kSchemaVersion` 5; adapter `migrate()` looks up the
  pinned hash by version and compares the recorded count with `migrations().size()`; the structural validator runs over
  the concatenated DDL.
- Port: `JournalEntry` record; reader `journalEntry(attempt)`, `attemptsForSession(session)`; transaction
  `insertJournalEntry`, `updateJournalEntry` (whole row, compare on attempt id).
- Journal: `IntentInput{task, reserveMicros, billable, requestDigest, budgetLimitMicros?, retryOf?}`;
  `Result<Intent> recordIntent`; `Result<DispatchPermit> beginDispatch(attempt)`;
  `Status dispatch(attempt, std::function<Status(const DispatchPermit&)>)`; `Result<BudgetUsage> budgetUsage(session)`;
  `setSaveTracker(const SaveTracker*)`. `DispatchPermit` has a private constructor (friend RequestJournal).
- Crash child scenarios: `intent-committed`, `dispatch-marked`, `after-send` (stand-in sender appends to
  `<db>.requests.log`).

## Project Structure

```text
src/workspace/schema/0005_request_journal.sql (new); cmake/MidiGenesisWorkspaceSchema.cmake; src/workspace/schema.cpp;
include/midigenesis/workspace/schema.h; src/workspace_qt/sqlite_store.cpp (migrate by version, journal rows)
include/midigenesis/workspace/store.h, request_journal.h; src/workspace/store.cpp, request_journal.cpp
tests/core_standalone/workspace_intent_check.cpp (new), workspace_schema_check.cpp; tests/scripts/test_workspace_schema.py,
test_workspace_sqlite_oracle.py; tests/workspace_qt/test_workspace_sqlite.cpp, test_workspace_crash.cpp;
tests/tools/workspace_crash_child.cpp; tests/CMakeLists.txt
docs/round3/research/mg-340-request-intent-journal.md; source S556 (IETF Idempotency-Key draft), reused S084 (RFC 9110)
```

## Merge note for the lead

Migrations 0002-0004 (provider budget/audit/transcripts) live on another branch. Expected textual conflicts: the
`foreach` list in cmake/MidiGenesisWorkspaceSchema.cmake, `migrations()` and the extern declarations in
src/workspace/schema.cpp, and the migration-list assertions in the schema tests/oracles. Resolution: keep all entries
ordered 1,2,3,4,5 and `kSchemaVersion = 5`.
