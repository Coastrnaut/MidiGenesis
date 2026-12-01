# Tasks: MG-565 Concurrent edit race

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/history-oracle.md
**Tests**: required (constitution V; first run recorded in .autonomy/evidence/MG-565/)

## Phase 1: Setup

- [X] T001 Register `test_fault_edit_race` (QtTest, mg_workspace_qt, RUN_SERIAL, TIMEOUT 600) in tests/fault_storage.cmake
- [X] T002 [P] Research note docs/round3/research/mg-565-concurrent-edit-race.md and sources S922, S923 in docs/research/sources.json and source-register.md

## Phase 2: Foundational

- [X] T003 Song fixture (Lead + Bass, 8 bars), writer-queue factory, step runner (observe, edit lead, edit bass, undo, stage, approve with stale -> rebaseCandidate -> approve or conflict) and the history oracle per contracts/history-oracle.md in tests/workspace_qt/test_fault_edit_race.cpp

## Phase 3: User Story 1 - edits never overwritten (P1)

- [X] T004 [US1] Slot `everyInterleaving`: all 21 orderings of person [observe, edit lead, observe, edit bass, undo] and assistant [stage, approve], each with the bass edit on bar 7 (disjoint) and bar 4 (colliding), each on a fresh copy; oracle after each; require at least one re-validated approval and one staged conflict
- [X] T005 [US1] Run before any repair and record the first-run log in .autonomy/evidence/MG-565/red-phase.log (any violation becomes a repair task)

## Phase 4: User Story 2 - real concurrency (P2)

- [X] T006 [US2] Slot `randomizedThreads`: 40 runs, seeds 565000..565039, two real threads submitting with seeded 0..3 ms delays; oracle after each; seeds printed

## Phase 5: Polish

- [X] T007 Release build + targeted ctest (edit race, edit_sync, conflict_resolution, candidate_store, workspace_writer); core-only Release build + core ctest; evidence README in .autonomy/evidence/MG-565/
- [X] T008 `python -I scripts/research_check.py` and `ctest -R "^(governance|docs)\."`

## Dependencies

T001-T003 -> T004 -> T005 -> T006 -> T007/T008.

## Phase 6: Convergence

- [X] T009 Add slot `approveWithoutCandidate` in tests/workspace_qt/test_fault_edit_race.cpp (approve before any stage: nothing stored, history rules hold) per Spec Edge Cases (partial)
