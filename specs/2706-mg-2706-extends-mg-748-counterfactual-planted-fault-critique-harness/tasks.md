# Tasks: MG-2706 counterfactual checks report

**Input**: spec.md, plan.md (D1-D8), data-model.md, contracts/counterfactual-checks.md
**Tests**: requested (backlog.r8_433.ac01..ac04, each with a planted fault)

## Phase 1: Setup

- [x] T001 Declare the API (CounterfactualChecksOptions, runCounterfactualChecks, briefCheckerMutations, melodyAudibility, frozen expectation text and sha256) in include/midigenesis/orchestration/critique_counterfactual_checks.h

## Phase 2: Foundational

- [x] T002 Embed the expectation table v1 (direction +1|-1|0, min_change 0.01, one row per mapped metric) with its sha256 and the loader refusing `counterfactual_checks.expectation_changed` / `counterfactual_checks.expectation_invalid` in src/orchestration/critique_counterfactual_checks.cpp

## Phase 3: User Story 1 - magnitude, overlap, control (P1)

**Independent test**: backlog.r8_433.ac01 on a repo MGL fixture.

- [x] T003 [US1] Magnitude rows per scored pair (normalized `computeAllMetrics` values, unknown -> null, change rounded to 6 decimals), overlaps from the frozen mapping, ambiguous mentions and control rows (scorePair on original vs original) in src/orchestration/critique_counterfactual_checks.cpp
- [x] T004 [US1] Test ac01 (rows complete, an overlap such as off_key_notes/bass_non_chord_tones on harmony.chord_tone_ratio, control rows present, changed expectation text refused, byte-identical twice, MG-748 report unchanged) in tests/core_standalone/mg2706_counterfactual_checks_check.cpp

## Phase 4: User Story 2 - checker mutations (P1)

**Independent test**: backlog.r8_433.ac02.

- [x] T005 [US2] briefCheckerMutations: brief from the song (tempo, key, metre), baseline_not_met, tempo +20 BPM, transpose +6, metre 4/4<->3/4 on copies, flipped items and single_property, injectable checker in src/orchestration/critique_counterfactual_checks.cpp
- [x] T006 [US2] Test ac02 (each mutation flips only its item; a planted checker whose tempo item also reads the key gives single_property false) in tests/core_standalone/mg2706_counterfactual_checks_check.cpp

## Phase 5: User Story 3 - metric validation and preservation (P2)

**Independent test**: backlog.r8_433.ac03.

- [x] T007 [US3] Matrix rows (size 8, moves_under_own, also_moves_under) and preservation rows (tolerance 0.05, unrelated families) in src/orchestration/critique_counterfactual_checks.cpp
- [x] T008 [US3] Test ac03 (every mapped metric has a matrix row; at least one metric per scored class moves under its own class; preservation rows exclude the class's own and overlapping metrics; preserved equals |change| <= 0.05) in tests/core_standalone/mg2706_counterfactual_checks_check.cpp

## Phase 6: User Story 4 - melody audibility (P2)

**Independent test**: backlog.r8_433.ac04.

- [x] T009 [US4] melodyAudibility (per bar, role Lead/Melody, same-program non-drum parts, masked when gap < 3, `not_applicable` `no_melody`) in src/orchestration/critique_counterfactual_checks.cpp
- [x] T010 [US4] Test ac04 (same-program pad overlapping bars 3-4 found with bar and track; pad an octave below none; other program none; no melody not_applicable) in tests/core_standalone/mg2706_counterfactual_checks_check.cpp

## Phase 7: Polish

- [x] T011 Register backlog.r8_433.ac01..ac04 in tests/core/CMakeLists.txt; reconfigure; regenerate tests/resources/generated/reference/interfaces/interface-index.json for the new schema literal
- [x] T012 Build mg_core_tests, run backlog.r8_433., core/cli.r6_critique_counterfactual and governance.(interface_index|r6_test_honesty); plant the MG-748 revert (checks report returns an error) and record that all four ac tests fail

## Dependencies

T001 -> T002 -> T003/T005/T007/T009 (same file, sequential) -> tests -> T011 -> T012. MVP: US1.
