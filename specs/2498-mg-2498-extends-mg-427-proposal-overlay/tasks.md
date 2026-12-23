# Tasks: Walk and accept changes one by one (MG-2498)

**Input**: spec.md, plan.md, data-model.md, contracts/change-walk.md
**Tests**: requested (test `backlog.r8_225.ac01`).

## Phase 1: Setup

- [X] T001 Confirm `approveCandidate`, `DocumentBridge::approve` (baseToken, origin) and `checkNotePatch` signatures and record them in specs/2498-mg-2498-extends-mg-427-proposal-overlay/research.md

## Phase 2: Foundational

- [X] T002 Create include/midigenesis/orchestration/change_walk.h: `WalkDecision`, `WalkStep`, `ChangeWalk`, `startChangeWalk`, `decide`, `nextUndecided`, `previous`, `walkPatch`, `applyChangeWalk`, documented with the contract

## Phase 3: User Story 1 - walk and keep some (P1)

- [X] T003 [US1] Implement `startChangeWalk` in src/orchestration/change_walk.cpp: one step per operation, ordered by bar, beat, track, operation (remove, change, add), patch order; cue "+", "x", "~"; review.walk.empty for an empty patch
- [X] T004 [US1] Implement `decide`/`nextUndecided`/`previous`/`walkPatch` (review.walk.step outside 1..N)
- [X] T005 [US1] Implement `applyChangeWalk`: all accepted -> `approveCandidate`; else `checkNotePatch` on the base score (review.walk.revalidate) and `person.approve(candidate, record.baseToken, label, record.branch)` with the label "<label> - Walk of proposal <hash12>: accepted steps a, b of N"

## Phase 4: User Story 2 - refusals (P1)

- [X] T006 [US2] Refuse in order review.walk.not_permitted (caller not the person), review.walk.undecided, review.walk.empty before any write

## Phase 5: Tests and polish

- [X] T007 Write tests/core_standalone/change_walk_check.cpp: 5 operations in bars 1-4 (2 adds, 1 removal, 2 changes); order and cues; decisions 1 accept, 2 reject, 3-5 accept; applied version equals base plus accepted ops note for note; full acceptance equals the approval content; refusals (undecided, empty, agent, stale after a person edit, other branch) write nothing; candidate unchanged; planted walk applying a rejected step caught
- [X] T008 Register `backlog.r8_225.ac01` in tests/core/CMakeLists.txt, dropped row in tests/governance/gate_core_step/core-step-dropped-tests.tsv
- [X] T009 Build mg_core_tests; run `^backlog\.r8_225\.ac01$` with the MG-427/MG-498 checks and `^governance\.(r6_test_honesty|gate_core_step_dropped_list)$`

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> T009.

## Phase 6: Convergence

- [X] T010 Add to tests/core_standalone/change_walk_check.cpp a walk whose record names another branch than the person's: applying it with some steps accepted and with every step accepted is refused with ws.bridge.branch and writes nothing per FR-006 (partial)
- [X] T011 In src/orchestration/change_walk.cpp applyChangeWalk, treat a record that names no branch as prepared for main: refuse with ws.bridge.branch, before anything is written, when the person's active branch is not the main branch; add that case to tests/core_standalone/change_walk_check.cpp per Clarifications Q1 (partial)
- [X] T012 Add to tests/core_standalone/change_walk_check.cpp a proposal with operations on the same bar and beat (a removal, a change and an add on one track, and one on a second track with an earlier name) and check the order: track name, then remove, change, add per Edge Cases (partial)
