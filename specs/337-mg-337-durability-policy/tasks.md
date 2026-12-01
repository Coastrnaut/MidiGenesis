---

description: "Task list for MG-337 Durability policy"
---

# Tasks: MG-337 Durability policy

**Input**: Design documents from `specs/337-mg-337-durability-policy/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/durability.md, quickstart.md
**Tests**: Requested (test-first, constitution V). Red-phase log before implementation.

## Phase 1: Setup

- [X] T001 Register new tests in tests/CMakeLists.txt: `core.workspace_durability_standalone` (tests/core_standalone/workspace_durability_check.cpp, mg_core only) and QtTest `test_workspace_durability` (tests/workspace_qt/test_workspace_durability.cpp, links mg_workspace_qt)
- [X] T002 Add research sources S550-S552 to docs/research/sources.json and docs/research/source-register.md; write docs/round3/research/mg-337-durability-policy.md

## Phase 2: Foundational

- [X] T003 Declare the contract in include/midigenesis/workspace/durability.h exactly as contracts/durability.md (DurabilityClass durable|fallback|read_only|refused, EffectiveModes, DurabilityRequest, DurabilityReport, assessDurability, isNetworkPath, durabilityEventPayload, SaveState clean|pending|saving|saved|failed, SaveView, SaveTracker) with a stub src/workspace/durability.cpp so tests compile and fail (red phase)

## Phase 3: User Story 1 - Saving is only claimed after it really happened (P1) - MVP

**Independent test**: tracker transitions and queue integration on the memory store; hook at COMMIT on a real file.

- [X] T004 [P] [US1] Write tracker tests in tests/core_standalone/workspace_durability_check.cpp: saved only via committed(token); failed sticky across markPending/beginSave; committed after failure clears; criticalPersistenceAvailable false while failed; concurrent updates from 4 threads stay consistent
- [X] T005 [P] [US1] Write queue integration test in tests/core_standalone/workspace_durability_check.cpp: WriterQueue::setSaveTracker; a job observing the tracker inside the service sees saving (not saved); MemoryWorkspaceStore::failNextCommitForTest makes the tracker failed and the snapshot unchanged
- [X] T006 [P] [US1] Write tests/workspace_qt/test_workspace_durability.cpp `savedOnlyAfterCommit`: statement hook at the COMMIT statement asserts tracker.view().state != saved and a second connection does not see the new revision; `faultAtCommitIsSticky`: hook returns an I/O error at COMMIT, commit fails with ws.store.io, tracker failed, second connection and reopen see the previous head
- [X] T007 Record red-phase build/test log in .autonomy/evidence/MG-337/red-phase.log
- [X] T008 [US1] Implement SaveTracker in src/workspace/durability.cpp (mutex; committed is the only transition to Saved)
- [X] T009 [US1] Add WriterQueue::setSaveTracker in include/midigenesis/workspace/writer_queue.h and src/workspace/writer_queue.cpp: beginSave when a commit/restore/createBranch/checkpoint job starts on the writer thread, finish(result) after the service returns
- [X] T010 [US1] Add StatementInfo/StatementHook and setStatementHookForTest to include/midigenesis/workspace_qt/sqlite_store.h; in src/workspace_qt/sqlite_store.cpp count statements per write transaction (BEGIN excluded, COMMIT included, ROLLBACK never hooked) and replace execution by the returned error

## Phase 4: User Story 2 - Durable settings are verified and recorded (P1)

**Independent test**: open a file for writing, read `durability.verified`, compare to Python's pragma reads.

- [X] T011 [P] [US2] Tests in workspace_durability_check.cpp: assessDurability matrix (wal/2/fk → durable; wal/3 → durable; wal/1 → refused ws.store.pragma; fk off → refused ws.store.pragma; delete without fallback → refused ws.store.durability; delete with fallback → fallback; memory with fallback → refused; read-only delete → read_only); payload JSON keys and no path
- [X] T012 [P] [US2] Test `recordsEffectiveModes` in test_workspace_durability.cpp: one durability event per writable open, payload equals durability() report and diagnostics(); read-only open writes nothing (file hash unchanged) and reports modes
- [X] T013 [US2] Implement assessDurability, durabilityClassName, durabilityEventPayload in src/workspace/durability.cpp
- [X] T014 [US2] In src/workspace_qt/sqlite_store.cpp: build EffectiveModes after reading back, apply assessDurability, store the report, expose `durability()`, and after migrations append the durability event in its own BEGIN IMMEDIATE/COMMIT (failure fails the open)
- [X] T015 [US2] Extend tests/scripts/test_workspace_sqlite_oracle.py: the latest durability.verified payload matches Python's journal_mode and the payload has no path

## Phase 5: User Story 3 - Unsafe storage refused, explicit fallback (P2)

**Independent test**: `:memory:` refused; simulated WAL refusal refused without and opened as fallback with the option.

- [X] T016 [P] [US3] Tests in workspace_durability_check.cpp: isNetworkPath for `\\srv\share\a`, `//srv/share`, `\\?\UNC\srv\s`, `\\?\C:\x`, `\\.\pipe`, `C:\x`, relative paths
- [X] T017 [P] [US3] Tests in test_workspace_durability.cpp: `memoryTargetRefused` (ws.store.durability with and without fallback), `simulatedWalRefusal` (refused by default; with allowRollbackFallback opens with journal delete, synchronous 2, class fallback, event records fallback), `networkWarning` via the pure check; every refusal message contains no part of the database path (FR-012)
- [X] T018 [US3] Implement isNetworkPath; add SqliteOptions::allowRollbackFallback and simulateWalUnavailableForTest; switch to `PRAGMA journal_mode = DELETE` only when the fallback was chosen; attach network_location warning

## Phase 6: Polish

- [X] T019 Run quickstart: Release build + targeted ctest, core-only build + core test; save logs under .autonomy/evidence/MG-337/
- [X] T020 Run existing workspace regression tests (`workspace_`) and python -I scripts/research_check.py; fix regressions
- [X] T021 Update the contract header comments in include/midigenesis/workspace_qt/sqlite_store.h and the ADR-independent research note limits (no power-cut claim)

## Dependencies

T003 → tests (T004-T006, T011-T012, T016-T017) → T007 red log → implementation. US1 and US2 share the adapter file
(serial). US3 depends on T014 (open sequence).

## Parallel examples

T004, T005, T006 in parallel (different files); T011 and T012 in parallel.

## Implementation strategy

MVP = US1 (tracker + hook). Then US2 recording, then US3 fallback. Optional real validation (not automated): opening
a workspace on an actual network share or a removable FAT volume; recorded separately if ever performed.

## Phase 7: Convergence

- [X] T022 Stop writing a durability event on every writable open: reader stores opened writable (WriterQueue readers via openReader) now block on BEGIN IMMEDIATE behind the writer, starving readers (test_workspace_writer readerSnapshots == 0 in about 1 of 10 runs); record only when the effective modes differ from the latest durability.verified record (read without a write lock first), and test the change-detection on real files in tests/workspace_qt/test_workspace_durability.cpp per FR-003 / SC-004 (contradicts)
- [X] T023 Run the Qt-free core build and the core durability test and save logs under .autonomy/evidence/MG-337/ per plan: native verification (missing)
