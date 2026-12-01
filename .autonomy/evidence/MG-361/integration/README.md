# Integration of MG-337..341 (durability) with MG-357..361 (orchestration) and MG-485 (provider ledger)

Lead-assigned integration task, recorded here and in `.autonomy/evidence/MG-361/integration/` (same content).
Spec Kit was not run for it: the work belongs to the features being integrated.

## Commits (integration branch, on top of main 9348e79)

1. Merge of the MG-337..341 branch: only research files conflicted (sources S550..S557 kept beside S560..S573; review
   inventory rows ordered by ID).
2. Merge of the MG-357..361 branch, with the storage port unified:
   - One record type per table: `WorkspaceSessionRecord` (sessions) and `TaskRecord` (tasks, typed MG-319
     `TaskStatus`). The MG-359 `SessionRow`/`TaskRow` and the duplicate `SessionMode`/`SessionStatus` enums and name
     functions were removed; `TaskRecord` took the MG-359 defaults (`readSet`/`writeSet` `[]`, profile `offline`).
   - One set of store methods: `session(id)`, `task(id)`, `sessions()`, `tasks(session)`, `taskDependencies`,
     `eventsFor`, `insertSession`, `insertTask`, `updateSession`, `updateTask`, `insertTaskDependency`,
     `setTaskStatus`. The memory store keeps sessions and tasks in insertion order (one container each); the SQLite
     store has one reader per table.
   - The session service projects lifecycle states onto `TaskStatus` via `taskStatusFromName(workspaceStatusOf(...))`.
   - Research sources S580..S586 (MG-361) added to the Round 3 review inventory.
3. `fix(integration)`: one accounting truth and a move-only permit.
   - Migration 0006 `request_journal_provider_link` (contiguous 0001..0006, pinned SHA-256, `kSchemaVersion` 6):
     `request_journal.provider_attempt_id` references `provider_attempts(id)` with a unique index.
   - A journal intent may link a fresh MG-485 ledger reservation; the journal then keeps no reservation of its own
     (`reserveMicros` must be 0), journal usage reads the linked row's charge, and `RequestJournal::accountedMicros`
     totals ledger rows once (the ledger's own `sumUsage`) plus unlinked journal attempts.
   - `DispatchPermit`: copy constructor and copy assignment deleted, nothrow move, `consume()` succeeds once
     (`ws.journal.permit_spent` afterwards); `dispatch()` moves the permit into the sender.

## Tests

- `core.workspace_budget_link_standalone` (memory store) and `test_budget_link_sqlite` (real file, close and reopen
  as the crash/restart): one dispatched request reserved at 5000 is counted 5000 in the journal view, the ledger
  view and the single total, before and after both recoveries (not 10000); a settled second request (700) and an
  unlinked journal request (300) give 6000 once; the link survives another restart. Static asserts: not copy
  constructible, not copy assignable, nothrow move constructible; runtime: a second `consume()` and a moved-from permit
  send nothing.
- Schema: `core.workspace_schema_standalone` (v6, ALTER TABLE link parsed as a foreign key, migration planning),
  `tests/scripts/test_workspace_schema.py` (0006 pin, FK, unique index, NULL default, missing target refused),
  oracle DDL list extended.

Logs in this folder: `build-release.log`, `ctest-release-full.log`, `core-configure.log`, `core-build-debug.log`,
`ctest-core-debug.log`.
