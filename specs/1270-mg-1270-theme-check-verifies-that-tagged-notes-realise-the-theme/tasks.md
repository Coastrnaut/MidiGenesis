# Tasks: Theme check verifies that tagged notes realise the theme

**Input**: Design documents from `specs/1270-mg-1270-theme-check-verifies-that-tagged-notes-realise-the-theme/`

**Tests**: asked for by the acceptance rows. They are written and compiled in this work; every run is deferred to the final test run (build-1000 rules).

Group note: MG-1264, MG-1270 and MG-1233 share the analyze command and `cli.studio_analyze_reports`; the first feature adds the script, the others add their checks.

## Phase 1: Setup

- [x] T001 Read the existing finding, analysis and analyze command code (include/midigenesis/analysis/findings.h, src/cli/studio/studio_album_export.cpp)

## Phase 2: Foundational

- [x] T002 Declare report types, measurement and JSON functions in include/midigenesis/analysis/theme_check.h per data-model.md

## Phase 3: User Story 1 (Priority: P1)

**Independent test**: CTest `core.theme_check`.

- [x] T003 [US1] Write tests/core_standalone/theme_check_check.cpp: three sections untouched (1, no finding); section 2 re-pitched (tagged stays 1 = planted failure, realised 2/3, one finding); moved by two steps (realised); one of two statements off (0.5, not flagged); cut statement; key change; doubled onset; note-less, tag-less and one-note themes; a compiled plan realises its theme; `longform.theme_recurrence` equals the tagged figure
- [x] T004 [US1] Register `core.theme_check` in tests/core/CMakeLists.txt
- [x] T005 [US1] Implement the measurement in src/analysis/theme_check.cpp (FR-001..FR-009)

## Phase 4: the command output

Serves user story 1: the block reaches the person.

- [x] T006 [US1] Print the block `theme_check` for `--all` and describe it in the output schema in src/cli/studio/studio_album_export.cpp; nothing changes without `--all`
- [x] T007 [US1] Check the block through the real command in tests/cli/studio_analyze_reports.cmake (registered as `cli.studio_analyze_reports` in tests/cli/CMakeLists.txt): block present with schema and the tagged figure equal to the registry value

## Phase 5: Polish

- [x] T008 Compile mg_core, the test program and the command-line programs; record it in evidence/build.txt
- [X] T009 Run `core.theme_check` and `cli.studio_analyze_reports` (both passed in the full gate run 20261222T152728Z (evidence of MG-1807, revision c80b3955bc, Release, 3856 tests, 0 failed, 8 skipped))

## Dependencies

Phase 2 before 3, 3 before 4; Phase 5 last.

## Parallel opportunities

Test files and core files are different files and can be written side by side.

## Implementation strategy

User story 1 alone is a usable first version; the later stories add cases to the same files.
