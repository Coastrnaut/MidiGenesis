# Tasks: MG-2379 critique iteration policies

**Input**: spec.md, plan.md (D1-D8), data-model.md, contracts/iteration-policies.md
**Tests**: requested (backlog.r8_106.ac01, ac02, ac03, ac05, each with a planted fault)

## Phase 1: Setup

- [ ] T001 Declare options (maxCollateralNotes "-1 off, 0..10000", newFindingSeverity "-1 off, 0..1", keepObligations, recordPareto), round fields (collateral, newFindings, paretoNonDominated, paretoCompared), IterationObligation, result obligations, RoundDecisionInput/RoundDecision and the five functions of the contract in include/midigenesis/orchestration/critique_iteration.h

## Phase 2: Foundational

- [ ] T002 Implement iterationFindingKey and decideIterationRound (FR-009 order; MG-219 reason strings unchanged) and route the loop's decision through it; validate the new options in src/orchestration/critique_iteration.cpp

## Phase 3: User Story 1 - collateral bound and minimal candidate (P1)

- [ ] T003 [US1] iterationCollateralNotes (note-id diff; window per clarification) and the bound in the loop; minimalCandidateRound in src/orchestration/critique_iteration.cpp
- [ ] T004 [US1] Test ac01 (bound 0: every accepted round collateral 0; decision with collateral 3 > bound 1 rejected with the contract text; minimal candidate's transaction saved and loaded reproduces the revision; no accepted round -> none) in tests/core_standalone/mg2379_iteration_policies_check.cpp

## Phase 4: User Story 2 - new-finding policy (P1)

- [ ] T005 [US2] New-finding branch of decideIterationRound and `new_findings` recording in src/orchestration/critique_iteration.cpp
- [ ] T006 [US2] Test ac02 (planted pair with a new severity-0.9 finding rejected; below threshold and policy off follow the MG-219 rule) in tests/core_standalone/mg2379_iteration_policies_check.cpp

## Phase 5: User Story 3 - obligations and model-text independence (P1)

- [ ] T007 [US3] Obligation set in the loop (resolved keys of accepted rounds) and its branch in decideIterationRound in src/orchestration/critique_iteration.cpp
- [ ] T008 [US3] Test ac03 (planted reintroduction rejected naming the resolving round; loop result lists obligations; two fake providers with different commentary give identical decisions, reasons, obligations and final revision) in tests/core_standalone/mg2379_iteration_policies_check.cpp

## Phase 6: User Story 4 - Pareto record (P2)

- [ ] T009 [US4] paretoNonDominated and its recording per round when recordPareto in src/orchestration/critique_iteration.cpp
- [ ] T010 [US4] Test ac05 (A dominated by B; loop with record on gives every round with candidates the flag and count; record off: JSON equals the default run) in tests/core_standalone/mg2379_iteration_policies_check.cpp

## Phase 7: Polish

- [ ] T011 JSON fields only when on (iterationResultToJson); register backlog.r8_106.ac01/ac02/ac03/ac05 in tests/core/CMakeLists.txt
- [ ] T012 Build mg_core_tests and test_orch_iteration; run the four ac tests and test_orch_iteration; plant each policy disabled inside decideIterationRound and record the failing ac test

## Dependencies

T001 -> T002 -> stories (same source file, sequential) -> T011 -> T012. MVP: US1 + US2.
