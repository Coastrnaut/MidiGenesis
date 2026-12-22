# Tasks: Groove descriptors with a shuffled-pairing baseline

**Input**: Design documents from `specs/1233-mg-1233-groove-descriptors-with-a-shuffled-pairing-baseline/`

**Tests**: asked for by the acceptance rows. They are written and compiled in this work; every run is deferred to the final test run (build-1000 rules).

Group note: MG-1264, MG-1270 and MG-1233 share the analyze command and `cli.studio_analyze_reports`; the first feature adds the script, the others add their checks.

## Phase 1: Setup

- [x] T001 Read the existing finding, analysis and analyze command code (include/midigenesis/analysis/findings.h, src/cli/studio/studio_album_export.cpp)

## Phase 2: Foundational

- [x] T002 Declare report types, measurement and JSON functions in include/midigenesis/analysis/groove_baseline.h per data-model.md

## Phase 3: User Story 1 (Priority: P1)

**Independent test**: CTest `core.groove_baseline`.

- [x] T003 [US1] Write tests/core_standalone/groove_baseline_check.cpp: four-on-the-floor value 1, mean below 0.6, at most 5% of draws at the value; same seed same report, other seed other mean; pairing bars alone would return the value (planted failure); values equal to the registry report; input song unchanged
- [x] T004 [US1] Register `core.groove_baseline` in tests/core/CMakeLists.txt
- [x] T005 [US1] Implement the measurement in src/analysis/groove_baseline.cpp (FR-001..FR-005, FR-007..FR-009)

## Phase 4: User Story 2 (Priority: P2)

**Independent test**: CTest `core.groove_baseline`.

- [x] T006 [US2] Add to tests/core_standalone/groove_baseline_check.cpp: house range present with fit; no style and a style without range give null with a reason; no bass; one part; meter change keeps bar contents among equal meters
- [x] T007 [US2] Implement the cases in src/analysis/groove_baseline.cpp (FR-002, FR-006)
- [x] T008 [US2] Print the block `groove_baseline` for `--all` and describe it in the output schema in src/cli/studio/studio_album_export.cpp; nothing changes without `--all`
- [x] T009 [US2] Check the block through the real command in tests/cli/studio_analyze_reports.cmake (registered as `cli.studio_analyze_reports` in tests/cli/CMakeLists.txt): five descriptors with value, shuffled_baseline and reference fields; a value-only entry fails

## Phase 5: Polish

- [x] T010 Compile mg_core, the test program and the command-line programs; record it in evidence/build.txt
- [X] T011 Run `core.groove_baseline` and `cli.studio_analyze_reports` (both passed in the full gate run 20261222T152728Z (evidence of MG-1807, revision c80b3955bc, Release, 3856 tests, 0 failed, 8 skipped))

## Dependencies

Phase 2 before 3, 3 before 4; Phase 5 last.

## Parallel opportunities

Test files and core files are different files and can be written side by side.

## Implementation strategy

User story 1 alone is a usable first version; the later stories add cases to the same files.
