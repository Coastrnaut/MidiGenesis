# Tasks: Explanation consistency across seeds and repeats (MG-749, R6-162)

**Input**: spec.md, plan.md (D1-D6), data-model.md, contracts/critique-consistency.md, research.md, quickstart.md
**Tests**: requested (test-first): `core.r6_critique_consistency`, `cli.r6_critique_consistency`

## Phase 1: Setup

- [X] T001 Write tests/r6/critique/consistency/fixtures.json: constructed slice pairs (ConsistencySlice: metric, kind, bar, bars, track, known, value, flagged) with expected {unchanged, flips}: identical lists (0 flips), a median-shift pair (one unchanged slice flips), a value change beyond 0.005 (not unchanged), a value change within 0.005 (unchanged), a slice known in one list only, a key present in one list only; plus a README

## Phase 2: Foundational (tests first)

- [X] T002 Write tests/r6/critique/consistency/consistency_check.cpp (core.r6_critique_consistency): every fixtures.json case scored exactly by compareSlices; repeat identity holds on main-01 and main-02; identical scores give 0 flips and every known slice unchanged; a constructed median-shift score pair (one bar's notes kept, the rest changed) counts that bar unchanged for an unchanged metric and its flip agrees with |v - median| >= 0.15 computed from both localisations; mock map stability over mock seeds 1..5 reports 0 differing maps, label mock, cost 0; output byte-identical twice; register in tests/core/CMakeLists.txt

## Phase 3: User Story 1 - Measure consistency (P1)

- [X] T003 [US1] Declare ConsistencySlice, PairComparison, compareSlices, compareScores, repeatIdentity, mockMapStability and consistencyJson in include/midigenesis/orchestration/critique_check_consistency.h
- [X] T004 [US1] Implement them in src/orchestration/critique_check_consistency.cpp (plan D1-D4, D6; precision 0.005, threshold 0.15, critic default metrics, rate null when unchanged is 0)
- [X] T005 [US1] Build and run core.r6_critique_consistency until green

## Phase 4: User Story 2 - Studio command (P1)

- [X] T006 [US2] Write tests/r6/critique/consistency/r6_critique_consistency.cmake (exit 0 outcome measured on main-01 with --seeds 1,2; one pair; byte-identical twice; mock label mock; usage exits 2 for one seed, a bad seed, a duplicate seed, positional words, no input; a .mgproj-like non-MGL input exit 2) and register cli.r6_critique_consistency in tests/cli/CMakeLists.txt
- [X] T007 [US2] Implement src/cli/studio_critique_consistency.cpp (contract; compile at each seed; codes studio.usage.critique_consistency, studio.io.input, studio.parse.mgl, studio.validation.mgl), declare and register in src/cli/studio_core.h and src/cli/studio_commands.cpp
- [X] T008 [US2] Update any generated command census or catalog golden through its update path if the new command makes it stale

## Phase 5: Polish

- [X] T009 Count check: `ctest -N -R "^(core\.r6_critique_consistency|cli\.r6_critique_consistency)$"` gives Total Tests: 2
- [X] T010 Evidence under .autonomy/evidence/MG-749/ (test logs)

## Dependencies

T001 -> T002 -> T003..T005 (US1) -> T006..T008 (US2) -> T009..T010.

## Parallel opportunities

T001 and T006 touch different files; T003 can be drafted beside T002.

## Implementation strategy

MVP = US1 (the measures E48 needs); US2 exposes them through the studio CLI.

## Phase 6: Convergence

- [X] T011 Name the core measurement output and the command's `result` member as byte-identical in spec.md FR-006 and SC-003, and say `result` (not stdout) in the cli.r6_critique_consistency comment in tests/cli/CMakeLists.txt (the envelope revision id of the song import is per run; the test already compares `result`) per FR-006 (partial)
