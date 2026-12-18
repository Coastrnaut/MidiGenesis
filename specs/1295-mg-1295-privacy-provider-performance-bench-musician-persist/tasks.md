# Tasks: Commit and Undo timed separately on the million-note song (MG-1295)

**Input**: spec.md, plan.md, data-model.md, contracts/commit-undo-bench.md, quickstart.md
**Tests**: requested by the acceptance (`backlog.cap_0009.ac01_measure_commit_undo_million_notes`).

## Phase 1: Setup

- [X] T001 Register `commit_undo_bench_check` (mg_core_tests, links mg_core) as CTest `backlog.cap_0009.ac01_measure_commit_undo_million_notes` (PASS_REGULAR_EXPRESSION "commit_undo_bench_check: OK", TIMEOUT 900, RUN_SERIAL) in tests/core/CMakeLists.txt

## Phase 2: Foundational

- [X] T002 Declare CommitUndoBudgets (preview 250, commit 15000, undo 15000 ms), CommitUndoStages, CommitUndoReport and measureCommitUndo in include/midigenesis/workspace/commit_undo_bench.h

## Phase 3: User Story 1 - Store and Undo measured on their own (P1)

- [X] T003 [US1] Implement measureCommitUndo per contracts/commit-undo-bench.md (steady_clock per stage; multiset = sorted (track index, start, duration, pitch, velocity); `bench.edit.unchanged`; versions added counted from the branch history) in src/workspace/commit_undo_bench.cpp
- [X] T004 [US1] In tests/core_standalone/commit_undo_bench_check.cpp: notes1m in a MemoryWorkspaceStore, move the first note of track 3 up one semitone; three figures printed; 2 versions added; restored; timing verdict enforced only with NDEBUG

## Phase 4: User Story 2 - A fast preview cannot hide a slow store or Undo (P1)

- [X] T005 [US2] In the same check, on a small song with budgets 50 ms: stages slowed by 120 ms in commit and undo -> verdict fails naming "release-to-commit" and "undo", not "preview"; an Undo stage that does nothing -> fails on the multiset; an unchanged edit -> `bench.edit.unchanged`

## Phase 5: Polish

- [ ] T006 Build and run the check (Release)

## Dependencies

T001, T002 -> T003 -> T004, T005 -> T006. MVP = US1.
