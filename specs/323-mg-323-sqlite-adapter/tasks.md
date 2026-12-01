# Tasks: MG-323 SQLite adapter

**Input**: specs/323-mg-323-sqlite-adapter/ (plan, spec, data-model, contracts/sqlite-store.md)
**Tests**: required (constitution V), written first.

## Phase 1: Setup

- [X] T001 Add library mg_workspace_qt (src/workspace_qt/CMakeLists.txt, add_subdirectory in src/CMakeLists.txt under MIDIGENESIS_BUILD_QT) linking mg_core, Qt6::Core, Qt6::Sql only, plus a FATAL_ERROR architecture guard on its link list

## Phase 2: Foundational (tests first)

- [X] T002 Declare SqliteOptions ("busyTimeoutMs 0..600000, default 5000"), SqliteDiagnostics and SqliteWorkspaceStore (pimpl, no Qt includes) in include/midigenesis/workspace_qt/sqlite_store.h
- [X] T003 [P] Write tests/workspace_qt/test_workspace_sqlite.cpp: round trip through WorkspaceService and reopen, pragmas verified, effective foreign keys (raw insert with a missing blob rejected), hostile text, read-only store, busy with a second store, rollback on drop, corrupt blob, not-a-workspace file, newer schema, pin mismatch, thread affinity, one-transaction-per-store, symlink refusal, integrityProblems on a good file
- [X] T004 [P] Write tests/tools/workspace_sqlite_fixture.cpp (creates a workspace with commits, a draft branch, a merge, a checkpoint; prints counts) and tests/scripts/test_workspace_sqlite_oracle.py (Python sqlite3 read-only oracle per contracts/sqlite-store.md)
- [X] T005 Register test_workspace_sqlite, workspace_sqlite_fixture and governance.workspace_sqlite_oracle in tests/CMakeLists.txt; record red phase in .autonomy/evidence/MG-323/red-phase-build.log

## Phase 3: User Story 1 - persistence round trip (P1)

- [X] T006 [US1] Implement open (connection name, connect options, engine version, pragmas set and read back), migrations (statement splitter src/workspace_qt/sql_split.cpp, BEGIN IMMEDIATE, schema_migrations row) and existing-file verification in src/workspace_qt/sqlite_store.cpp
- [X] T007 [US1] Implement reader (BEGIN snapshot) and transaction (BEGIN IMMEDIATE, prepared inserts for workspace, branches, revisions + revision_parents, checkpoints, events; head update; COMMIT/ROLLBACK) and the SQL blob store (verified reads, byte-compared dedupe, 64 MiB bound)

## Phase 4: User Story 2 - proven settings (P1)

- [X] T008 [US2] Implement diagnostics() and integrityProblems() (integrity_check, foreign_key_check, blob re-hash)

## Phase 5: User Story 3 - hostile and damaged input (P1)

- [X] T009 [US3] Implement engine error mapping (busy, disk_full, permission, corrupt, constraint, io, sql), thread-affinity and one-transaction checks; extend scripts/workspace_access_check.py with a rule that src/workspace_qt never concatenates values into SQL (QString::arg / operator+ near prepare/exec)

## Phase 6: User Story 4 - read-only (P2)

- [X] T010 [US4] Implement read-only open (QSQLITE_OPEN_READONLY, no migration, no pragma writes that modify the file; write() -> ws.store.read_only)

## Phase 7: Polish

- [X] T011 Write docs/round3/research/mg-323-sqlite-adapter.md (S470, S471, S472, S478)
- [X] T012 Build Release -j 16, targeted ctest, core-only build and core ctest; logs to .autonomy/evidence/MG-323/
- [X] T013 Commit MG-323 scoped (no ledger edits)

## Dependencies

T001 -> T002 -> T003/T004 [P] -> T005 (red) -> T006 -> T007 -> T008 -> T009 -> T010 -> T011 -> T012 -> T013.

## Implementation strategy

MVP = US1 + US2 (persistent, verified store); US3/US4 harden the same source file.

## Phase 8: Convergence

- [X] T014 Add a symbolic-link refusal test (skipped when the host cannot create symlinks without privilege) in tests/workspace_qt/test_workspace_sqlite.cpp per T003 / Edge Cases (partial)
