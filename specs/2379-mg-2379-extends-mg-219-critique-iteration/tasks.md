---
description: "Task list for MG-2379 critique iteration policies"
---

# Tasks: MG-2379 critique iteration policies

**Input**: Design documents from `specs/2379-mg-2379-extends-mg-219-critique-iteration/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/iteration-policies.md, quickstart.md

**Tests**: requested by the spec (backlog.r8_106.ac01, ac02, ac03, ac05 and SC-002 planted faults). Code for these tasks
already exists on the branch; each task checks it against the contract, adjusts it where it differs, and runs it.

## Phase 1: Setup

- [X] T001 Confirm the backlog.r8_106.ac01/ac02/ac03/ac05 registrations call `mg_core_tests mg2379_iteration_policies_check <ac>` with PASS_REGULAR_EXPRESSION `mg2379_iteration_policies_check <ac>: OK` in tests/core/CMakeLists.txt, and that the check source is in the mg_core_tests sources

## Phase 2: Foundational

- [X] T002 Check the options in include/midigenesis/orchestration/critique_iteration.h against the data model ("-1 off, 0..10000" bound, "-1 off, 0..1" severity, obligations and Pareto off by default) and that validateIterationOptions in src/orchestration/critique_iteration.cpp refuses values outside them naming the field
- [X] T003 Check `decideIterationRound` in src/orchestration/critique_iteration.cpp applies the contract order (brief re-check, collateral, new finding, prior obligation, MG-219 rule) and reads no commentary field; fix any difference
- [X] T004 Check iterationResultToJson in src/orchestration/critique_iteration.cpp writes `collateral`, `new_findings`, `pareto_non_dominated`, `pareto_compared` and `obligations` only while their policy is on

## Phase 3: User Story 1 - collateral bound and minimal candidate (P1)

**Goal**: rounds with too much collateral are rejected; the minimal candidate is saved and reopened exactly.
**Independent Test**: backlog.r8_106.ac01.

- [X] T005 [US1] Check iterationCollateralNotes counts added, removed and modified notes by id outside [bar, bar+bars) or on another track (research R3) in src/orchestration/critique_iteration.cpp
- [X] T006 [US1] Check minimalCandidateRound returns the earliest accepted round whose after load equals the final load to 6 decimals, nullopt without accepted rounds, in src/orchestration/critique_iteration.cpp
- [X] T007 [US1] Run backlog.r8_106.ac01 (tests/core_standalone/mg2379_iteration_policies_check.cpp); plant: collateral check removed from decideIterationRound must make it fail

## Phase 4: User Story 2 - new finding policy (P1)

**Independent Test**: backlog.r8_106.ac02.

- [X] T008 [US2] Run backlog.r8_106.ac02; plant: new-finding check removed must make it fail

## Phase 5: User Story 3 - obligations and commentary independence (P1)

**Independent Test**: backlog.r8_106.ac03.

- [X] T009 [US3] Check the loop in src/orchestration/critique_iteration.cpp adds an accepted round's resolved keys to the obligation set in round order before the next round
- [X] T010 [US3] Run backlog.r8_106.ac03; plant: obligation check removed must make it fail

## Phase 6: User Story 4 - Pareto record (P2)

**Independent Test**: backlog.r8_106.ac05.

- [X] T011 [US4] Check paretoNonDominated uses lower is better over common names and treats no common name as not comparable, in src/orchestration/critique_iteration.cpp
- [X] T012 [US4] Run backlog.r8_106.ac05; plant: paretoNonDominated always true must make it fail

## Phase 7: Polish

- [X] T013 Run test_orch_iteration (MG-219) and the MG-674 recheck tests unchanged; confirm the defaults keep MG-219 JSON
- [X] T014 Run governance.interface_index (MODE=check, 0 defects) and governance.r6_test_honesty; add a honesty-reasons entry only if a new driver program was added
- [X] T015 Record AC-4 as a proposed split in the hand-back report; delete specs/2379-mg-2379-extends-mg-219-critique-iteration/RESUME.md in the last commit

## Dependencies

Phase 1 -> Phase 2 -> US1..US4 (independent of each other; all edit or test the same two files, so run them in order)
-> Polish.

## Parallel Example

T005, T006 and T011 read different functions and can be reviewed in parallel; the test runs share one build.

## Implementation Strategy

MVP: US1 (collateral and minimal candidate). Then US2, US3, US4, then Polish.
