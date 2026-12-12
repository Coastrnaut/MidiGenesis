# Tasks: Bar-copy and looping findings for leads

**Input**: Design documents from `specs/1264-mg-1264-bar-copy-and-looping-findings-for-leads/`

**Tests**: asked for by the acceptance rows. They are written and compiled in this work; every run is deferred to the final test run (build-1000 rules).

Group note: MG-1264, MG-1270 and MG-1233 share the analyze command and `cli.studio_analyze_reports`; the first feature adds the script, the others add their checks.

## Phase 1: Setup

- [ ] T001 Read the existing finding, analysis and analyze command code (include/midigenesis/analysis/findings.h, src/cli/studio/studio_album_export.cpp)

## Phase 2: Foundational

- [ ] T002 Declare report types, measurement and JSON functions in include/midigenesis/analysis/lead_repetition.h per data-model.md

## Phase 3: User Story 1 (Priority: P1)

**Independent test**: CTest `core.lead_repetition`.

- [ ] T003 [US1] Write tests/core_standalone/lead_repetition_check.cpp: eight equal bars give 7/8, 4, 7 and one finding on bars 1 to 8; a figure moved each bar gives 0 and no finding (planted failure)
- [ ] T004 [US1] Register `core.lead_repetition` in tests/core/CMakeLists.txt
- [ ] T005 [US1] Implement the measurement in src/analysis/lead_repetition.cpp (FR-002..FR-006, FR-009)

## Phase 4: User Story 2 (Priority: P1)

**Independent test**: CTest `core.lead_repetition`.

- [ ] T006 [US2] Add to tests/core_standalone/lead_repetition_check.cpp: through-composed lead, phrase played twice (4 bars, no finding), two copies against three, silent bars, meter change, two leads, melody line fallback, no melody
- [ ] T007 [US2] Implement the cases in src/analysis/lead_repetition.cpp (FR-002..FR-007)
- [ ] T008 [US2] Print the block `lead_repetition` for `--all` and describe it in the output schema in src/cli/studio/studio_album_export.cpp; nothing changes without `--all`
- [ ] T009 [US2] Check the block through the real command in tests/cli/studio_analyze_reports.cmake (registered as `cli.studio_analyze_reports` in tests/cli/CMakeLists.txt): block present with schema and leads under --all, absent without it, same bytes on repeat

## Phase 5: Polish

- [ ] T010 Compile mg_core, the test program and the command-line programs; record it in evidence/build.txt
- [ ] T011 Run `core.lead_repetition` and `cli.studio_analyze_reports` (run deferred to the final test run)

## Dependencies

Phase 2 before 3, 3 before 4; Phase 5 last.

## Parallel opportunities

Test files and core files are different files and can be written side by side.

## Implementation strategy

User story 1 alone is a usable first version; the later stories add cases to the same files.
