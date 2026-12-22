# Tasks: Close compaction and read-only fallback (MG-2784, extends MG-344)

**Input**: `specs/2784-mg-2784-extends-mg-344-checkpoint-compaction/` (plan, spec, research, data-model,
contracts/close-compaction.md, quickstart). Tests are requested by the acceptance (`backlog.r8_511.ac01..ac02`).

## Phase 1: Setup

- [X] T001 Add the `mg2784_close_compaction` program skeleton (cases ac01/ac02, `<case>: OK` line) in tests/workspace_qt/mg2784_close_compaction.cpp
- [X] T002 Register the program and `backlog.r8_511.ac01..ac02` (PASS_REGULAR_EXPRESSION, TIMEOUT 300, offscreen environment) in tests/qt/CMakeLists.txt

## Phase 2: Foundational

- [X] T003 Declare `CloseCompactionOutcome`, `closeCompactionOutcomeName`, `CloseCompaction`, `SqliteWorkspaceStore::closeCompacted()`, `SqliteOptions::simulateMissingSidecarFailureForTest` ("read-only opens only", default false) and `SqliteDiagnostics::readOnlyFallback`/`fallbackNotice` in include/midigenesis/workspace_qt/sqlite_store.h
- [X] T004 Add a `closed` state to the store implementation so every call after `closeCompacted()` fails with `ws.store.closed` and the destructor does nothing twice, in src/workspace_qt/sqlite_store.cpp

## Phase 3: User Story 1 - close compaction (P1)

**Independent test**: `backlog.r8_511.ac01`

- [X] T005 [US1] Implement `closeCompacted()` (busy inside a transaction; not_applicable when read-only; TRUNCATE checkpoint; journal_mode=DELETE → done, otherwise deferred; close and remove the connection; `sidecarsRemoved` from file checks; fixed sentences without paths) in src/workspace_qt/sqlite_store.cpp
- [X] T006 [US1] Case ac01: seed versions, checkpoints and events; deferred with a second connection (header still write-ahead, counts unchanged, second reads head); done alone (no helper files, header rollback, counts and integrity equal); writable reopen returns to write-ahead with the same counts; sentences have no path; read-only and in-transaction outcomes; in tests/workspace_qt/mg2784_close_compaction.cpp

## Phase 4: User Story 2 - read-only open without helper files (P1)

**Independent test**: `backlog.r8_511.ac02`

- [X] T007 [US2] Implement the read-only fallback in `SqliteWorkspaceStore::open` (read-only only; header says write-ahead; both helper files missing; immutable read-only URI open; diagnostics flag and fixed notice) and the simulation option in src/workspace_qt/sqlite_store.cpp
- [X] T008 [US2] Case ac02: read-only open after compaction (no helper file created, same head and music, write refused); simulated failure on a write-ahead song → fallback used, notice plain, same head and music, write refused with `ws.store.read_only`, file SHA-256 unchanged; writable open with the simulation never falls back; in tests/workspace_qt/mg2784_close_compaction.cpp

## Phase 5: Polish and verification

- [X] T009 Build `mg_qt_tests` through the token; run `^backlog\.r8_511\.` plus test_workspace_journal, test_workspace_store*, test_fault_disk_access, test_workspace_disk_faults
- [X] T010 Planted faults: (a) closeCompacted without the journal switch (MG-344 behaviour) → ac01 fails; (b) fallback removed → ac02 fails; revert each and record in the commit message
- [X] T011 Governance: `^governance\.(interface_index|r6_test_honesty)$` and the interface-index check (MODE=check, 0 defects); remove RESUME.md

## Dependencies

T001-T002 and T003-T004 first; US1 (T005-T006) and US2 (T007-T008) are independent but share sqlite_store.cpp and the
test file, so they run in order; then T009-T011.

## Parallel examples

T001/T002 beside T003 (different files).

## Implementation strategy

MVP = US1. Then US2.
