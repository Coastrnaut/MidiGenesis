# Tasks: Graded construct planting classes in the one planted-fixture generator (MG-717, R6-145)

**Input**: spec.md, plan.md, data-model.md, contracts/construct-planting.md
**Tests**: requested (test-first): core.r6_construct_levels, core.r6_construct_levels_labels, governance.r6_construct_levels_frozen

## Phase 1: Setup

- [X] T001 Register `core.r6_construct_levels` and `core.r6_construct_levels_labels` in tests/core/CMakeLists.txt (sources tests/r6/metamorphic/levels/construct_levels_check.cpp and construct_labels_check.cpp; args songs dir and levels dir) and `governance.r6_construct_levels_frozen` (cmake -P tests/r6/metamorphic/levels/frozen_check.cmake) in tests/governance/CMakeLists.txt; add `tests/r6/metamorphic/levels/*.json -text` to .gitattributes

## Phase 2: Foundational

- [X] T002 Declare `kConstructLevels = 6`, `kConstructSuiteVersion = 1`, `constructNames()`, `ConstructRequest` and `plantConstruct` in include/midigenesis/analysis/transform_suite.h (errors "construct.unknown", "construct.bad_level"; level 0..5)

## Phase 3: User Story 1 - graded levels with known truth (P1)

- [X] T003 [P] [US1] Write tests/r6/metamorphic/levels/construct_levels_check.cpp: compile main-01..24, plant 9 x 6 x 3 (seeds 20261203..20261205) twice and compare outputs and labels; level 0 output hash and SMF bytes equal the input, label planted 0; bad construct/level errors; regenerated manifest equals the committed bytes (CRLF tolerant); `--write <songs> <levels>` writes manifest.json and creates frozen.json only when missing
- [X] T004 [US1] Implement the nine construct classes in src/analysis/transform_suite_constructs.cpp per plan §Design (eligibility on the input, seeded selection per construct substream, planted = round_half_up(level x eligible / 5), motif min(level, eligible); label schema midigenesis.r6.planted_labels.v1 with class construct); include no metric/analysis header other than transform_suite.h
- [X] T005 [US1] Make validity::degrade in src/analysis/metric_validity.cpp a preset of pitch_order level 5 (same output as before)

## Phase 4: User Story 2 - labels equal direct counts (P1)

- [X] T006 [US2] Write tests/r6/metamorphic/levels/construct_labels_check.cpp: independent recount per construct from input/output (repeated bars, looped blocks, motif bars and existing, changed pitches and selected, moved onsets, moved chords, moved bass notes, flattened velocities, added notes) equals the label and the level rule; a planted label defect (planted + 1) is reported; degrade equality on syntheticCalibrationSet

## Phase 5: User Story 3 - freeze and no metric include (P2)

- [X] T007 [US3] Write tests/r6/metamorphic/levels/frozen_check.cmake: file(SHA256 manifest.json) equals frozen.json manifest_sha256 or the last deviation's `new` (reported); generator sources src/analysis/transform_suite.cpp and src/analysis/transform_suite_constructs.cpp include no header matching metric|evaluat|detector and no analysis header but transform_suite.h; prints "r6_construct_levels_frozen: OK"
- [X] T008 [US3] Generate and commit tests/r6/metamorphic/levels/manifest.json and frozen.json via `--write`

## Phase 6: Polish

- [X] T009 Count check: `ctest --preset agent-ninja-release -N -R "^(core\.r6_construct_levels|core\.r6_construct_levels_labels|governance\.r6_construct_levels_frozen)$"` gives Total Tests: 3
- [X] T010 Run the named tests plus the MG-287 Qt test (test_metric_validity) and MG-675 tests (core.r6_planted_transform*) in Release; write .autonomy/evidence/MG-717/
- [X] T011 Checklist count 0 and final report (core-release: lead gate, B6)

## Dependencies

T001, T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> T009..T011. MVP = US1 + US2.
Parallel: T003 and T006/T007 are different files and can be written together after T002.

## Phase 7: Convergence

- [X] T012 Exclude percussion-role tracks from pitch_order in src/analysis/transform_suite_constructs.cpp (degrade must stay unchanged on the calibration set and main songs) per Edge Cases "drum tracks never changed" (partial)
