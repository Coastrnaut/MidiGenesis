# Tasks: MG-2949 Every canon form named after MG-229 is proved by its own oracle

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/coverage-table.md
**Tests**: the feature is a test; every task writes or runs `test_canon_coverage`.

## Phase 1: Setup

- [X] T001 Create tests/unit/test_canon_coverage.cpp with the Qt test skeleton (MG_QTEST_GUILESS_MAIN, includes of strategy_test_support.h) and the four valid inputs of MG-230 (registers 48..84, 50..86, 45..81, 48..84; 8 bars; Piano role)

## Phase 2: Foundational

- [X] T002 Add the note key (start, duration, pitch), the span helpers (t0, t1, bar and beat length from the active metre) and the independent key test to tests/unit/test_canon_coverage.cpp

## Phase 3: User Story 1 - every named form is in the catalogue (P1)

Independent test: the coverageTable slot passes on its own.

- [X] T003 [US1] Add the nine-row coverage table of contracts/coverage-table.md and a slot that checks each id is registered, its category is "canon" and it gives notes on catalogueFixtureInput, in tests/unit/test_canon_coverage.cpp

## Phase 4: User Story 2 - the older three canons are what their names say (P1)

Independent test: the ownOraclesHold slot passes on 3 forms x 5 seeds x 4 contexts.

- [X] T004 [US2] Write the forward pairing oracle (onset order; image start + delay, pitch rule, duration cut to t1; unpaired only when the image starts at or after t1) in tests/unit/test_canon_coverage.cpp
- [X] T005 [US2] Write the octave image (one bar later, pitch - 12) and the inversion image (two beats later, nearest key pitch to 2 x axis - p, either on a tie; axis = earliest note's pitch) in tests/unit/test_canon_coverage.cpp
- [X] T006 [US2] Write the crab oracle (every note pairs with a distinct note at t0 + t1 - end, same pitch and duration) in tests/unit/test_canon_coverage.cpp
- [X] T007 [US2] Add the slot that runs the three forms on 5 seeds x 4 contexts and requires notes and its own oracle on every run, in tests/unit/test_canon_coverage.cpp

## Phase 5: User Story 3 - each oracle rejects a wrong form (P2)

- [X] T008 [US3] Add the slot that applies each oracle to the other two forms (must fail on at least one run each) and to planted mutations (one follower pitch + 1; one follower removed; must fail on every run where a follower exists), in tests/unit/test_canon_coverage.cpp

## Phase 6: Polish

- [X] T009 Add the baseline fingerprint slot (verifyBaselineFingerprints) in tests/unit/test_canon_coverage.cpp
- [X] T010 Build `test_canon_coverage` through the build token, run `^(test_canon_coverage|test_canonic_forms)$` through the test token, and record the result in RESUME.md
- [X] T011 Confirm the diff touches only tests/unit/test_canon_coverage.cpp and the spec folder (SC-004); delete RESUME.md

## Dependencies

T001 -> T002 -> T003; T002 -> T004 -> T005, T006 -> T007 -> T008; T009 after T001; T010 after all; T011 last.
All tasks edit one file, so none runs in parallel. MVP: Phase 3 (US1).
