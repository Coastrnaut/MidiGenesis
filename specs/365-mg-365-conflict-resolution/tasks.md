# Tasks: MG-365 Conflict resolution

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/conflict-resolution.md
**Tests**: required (test-first; red phase in `.autonomy/evidence/MG-365/`).

## Phase 1: Setup

- [X] T001 Declare the contract API with stubs in include/midigenesis/orchestration/conflict_resolution.h and src/orchestration/conflict_resolution.cpp
- [X] T002 Register `core.conflict_resolution` (tests/core_standalone/conflict_resolution_check.cpp) in tests/CMakeLists.txt

## Phase 2: User Story 1 - disjoint proposals rebased and rechecked (P1)

- [X] T003 [P] [US1] tests/unit/test_conflict_resolution.cpp: chorus bass candidate, verse drum edit on main, rebaseCandidate -> rebased new candidate on the new head with the same result hash; person approval keeps the drum edit and adds the bass notes; original stays listed; second rebase returns the same record and writes nothing; a newly locked target note makes the rebase a `recheck` conflict
- [X] T004 [P] [US1] tests/core_standalone/conflict_resolution_check.cpp: conflictsBetween empty for a disjoint change, write conflict for a shared cell
- [X] T005 [US1] Red phase log
- [X] T006 [US1] Implement conflictsBetween (write via overlapCells, id, read/lock/constraint/plan via MG-364, track) and rebaseCandidate (unchanged / rebased via checkNotePatch on the head and storeIngestedCandidate / conflict) with idempotent `candidate.conflict` and `candidate.rebased` events in src/orchestration/conflict_resolution.cpp

## Phase 3: User Story 2 - conflicts staged for review (P1)

- [X] T007 [P] [US2] Add the conflict matrix to tests/unit/test_conflict_resolution.cpp: same cell, same stable id (manual edit of a note the proposal modifies), read harmony, removed note, new lock, constraint, plan, track removed; each recorded with its reason, nothing stored, conflictRecords lists them after reopen
- [X] T008 [US2] Implement conflictRecords and the read-only behaviour (computed, not stored)

## Phase 4: User Story 3 - concurrent proposals with reads (P2)

- [X] T009 [P] [US3] Add mergeWithReads tests: harmony proposal then bass proposal reading that harmony -> conflict (read harmony); drum proposal elsewhere kept; shared stable id -> conflict; deterministic order
- [X] T010 [US3] Implement mergeWithReads

## Phase 5: Polish

- [X] T011 Research note docs/round3/research/mg-365-conflict-resolution.md; source S634; research checks
- [X] T012 Release and core builds; targeted tests; logs; commit

## Phase 6: Convergence

- [X] T013 Show that staged conflicts are listed after reopening the workspace (conflictRecords on a reopened service) in tests/unit/test_conflict_resolution.cpp, per T007 (partial)
- [X] T014 Note: concurrent read conflicts are exercised with note reads (a note patch cannot change chords; chord reads are covered by the rebase matrix), per US3 (partial)
