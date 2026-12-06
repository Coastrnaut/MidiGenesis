# Tasks: Property-based harness with seeded generation and shrinking (MG-711, R6-137)

**Input**: spec.md, plan.md, data-model.md, contracts/property-harness.md, research.md, quickstart.md
**Tests**: required (test-first): `core.r6_property_harness`, `core.r6_property_shrink`, `core.r6_property_planted_bug`.

## Phase 1: Setup

- [X] T001 Register the three programs and tests in tests/core/CMakeLists.txt (sources tests/r6/metamorphic/harness/{harness_check,shrink_check,planted_bug_check}.cpp; planted-bug test gets the counterexamples directory)

## Phase 2: Foundational

- [X] T002 Declare the API of contracts/property-harness.md in include/midigenesis/analysis/metamorphic_harness.h (GenSize bounds "maxTracks 1..8, maxBars 1..64, maxNotesPerBar 0..32"; verdicts pass|violation|inapplicable|unknown|not_checkable; schemas midigenesis.r6.property_run.v1 and midigenesis.r6.property_counterexample.v1)

## Phase 3: User Story 1 - seeded search finds a violation (P1)

- [X] T003 [P] [US1] Write tests/r6/metamorphic/harness/planted_bug_check.cpp: absolute-pitch metric declared invariant under transpose is found below case index 200 (US1-1); the report names case index, case seed, parameters, before/after
- [X] T004 [P] [US1] Write tests/r6/metamorphic/harness/harness_check.cpp part 1: interval-only metric passes 1,000 cases with 0 violations and bound 3/passed (US1-2); out-of-range transpose counted inapplicable with its reason (US1-3); known-change/undeclared declarations counted not checkable (US1-4); a metric returning unknown on one side is counted unknown (edge case); tempo equivariance `x 1/f` judged; a registry metric via registryMetric runs
- [X] T005 [US1] Implement generator, case seeds, drawCase, applyCase, judge, registryMetric and runProperty in src/analysis/metamorphic_harness.cpp

## Phase 4: User Story 2 - shrinking and counterexamples (P1)

- [X] T006 [US2] Write tests/r6/metamorphic/harness/shrink_check.cpp: shrunk planted bug has <= 4 notes and still violates (US2-1); steps tried/accepted and end reason reported (US2-2); MGL/SMF/JSON written, SMF replay and MGL compile reproduce the violation (US2-3)
- [X] T007 [US2] Implement the shrinker (fixed pass order, fixpoint or 2,000 steps, never removes the last note, rejects inapplicable steps) and counterexampleFiles/reportJson in src/analysis/metamorphic_harness.cpp

## Phase 5: User Story 3 - determinism (P2)

- [X] T008 [US3] Extend harness_check.cpp: same seed -> byte-identical SMF of generated songs, another seed differs (US3-1); size bounds and required elements hold (US3-3); extend planted_bug_check.cpp: two runs give byte-identical report and files and equal the committed sample (US3-2); `--write <dir>` regenerates the sample
- [X] T009 [US3] Generate and commit tests/r6/metamorphic/harness/counterexamples/ (planted-bug .mgl, .mid, .json)

## Phase 6: Polish

- [X] T010 Count check: `ctest --preset agent-ninja-release -N -R "^(core\.r6_property_harness|core\.r6_property_shrink|core\.r6_property_planted_bug)"` reports Total Tests: 3
- [X] T011 Run the named tests in Release and write .autonomy/evidence/MG-711/ (command, exit code, log sha256, revision)
- [X] T012 Checklist count 0 and final report (core-release build/tests: lead gate, B6)

## Dependencies

T001, T002 -> T003, T004 (parallel, different files) -> T005 -> T006 -> T007 -> T008 -> T009 -> T010..T012.
MVP = US1 + US2 (both P1).

## Phase 7: Convergence

- [X] T013 Reject shrink candidates that leave no pitched (non-drum) note in src/analysis/metamorphic_harness.cpp per Edge Cases "never an empty song" (partial)
