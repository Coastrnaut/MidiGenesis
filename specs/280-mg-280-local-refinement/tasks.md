# Tasks: MG-280 Local refinement

**Input**: Design documents from `specs/280-mg-280-local-refinement/`
**Tests**: requested (test-first)

## Phase 1: Setup

- [X] T001 Record existing evolution scope, the move-set decision and primary sources (with verification status) in specs/280-mg-280-local-refinement/research.md (FR-010)

## Phase 2: Foundational

- [X] T002 Declare RefinementMethod, ObjectivesFn, ConstraintFn, dominates, RefinementConfig ("iterations 1..1 000 000", "beamWidth 1..256", "beamExpansions 1..256", "initialTemperature >= 0", "0 < cooling <= 1"), RefinementStep, RefinementResult and refine in include/midigenesis/evolution/local_refinement.h (FR-001, FR-008)
- [X] T003 Write tests/unit/test_local_refinement.cpp before the implementation (fixture with region bars 0-3 and outside bars 4-7, known separable objective)
- [X] T004 Build the test against the missing implementation and record .autonomy/evidence/MG-280/red-phase-build.log

## Phase 3: User Story 1 - Region refinement with preserved constraints (P1)

- [X] T005 [US1] Test slots `hillClimbReachesKnownOptimum` and `hardConstraintAndLocksPreserved` in tests/unit/test_local_refinement.cpp (FR-003, FR-007, SC-001, SC-002)
- [X] T006 [US1] Implement configuration validation, proposals through applyMutation, the outside-region audit, constraint gating and hill climbing in src/evolution/local_refinement.cpp (FR-001..FR-003, FR-007)

## Phase 4: User Story 2 - Strategies (P2)

- [X] T007 [US2] Test slots `annealingAtZeroTemperatureEqualsHillClimb`, `annealingAcceptsWorseningAndKeepsBest`, `beamIsBoundedAndReachesOptimum`, `paretoArchiveNonDominated`, `dominanceOracle` in tests/unit/test_local_refinement.cpp (FR-004..FR-006, SC-003, SC-004)
- [X] T008 [US2] Implement annealing, bounded beam and Pareto acceptance in src/evolution/local_refinement.cpp

## Phase 5: User Story 3 - Errors and bounds (P3)

- [X] T009 [US3] Test slot `typedErrors` (bad config, unknown op, bad region, constraint violated, cancellation) in tests/unit/test_local_refinement.cpp (FR-009, SC-005)

## Phase 6: Polish

- [X] T010 [P] Add a local refinement section to docs/evolution/mutation-catalog.md
- [X] T011 Run test_local_refinement, test_mutation_catalog, test_evolution; tick tasks; commit `feat(mg-280): ...`
- [X] T012 Run the native gate on a clean tree (owner instruction: configure, build-debug, build-release, test-release, core-configure, core-build, core-test; Debug ctest skipped); commit `chore(mg-280): native gate evidence ...`

## Dependencies

T002 -> T003 -> T004 -> T006 -> T008 -> T009 -> T011 -> T012; T010 parallel.

## Implementation strategy

MVP = US1 (hill climbing with preservation); US2 and US3 complete the feature in the same commit.
