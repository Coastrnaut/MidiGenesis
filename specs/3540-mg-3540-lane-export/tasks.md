# Tasks: Lane export

**Input**: design documents in this folder. **Tests**: written and compiled, not run in this build phase.

## Phase 1: Setup

No setup task: new source files are found by the build.

## Phase 2: Foundational

- [ ] T001 Add `programChanges` and the lane pack (stem names, tempo file, `lane_layout`) to `src/export/production_midi.cpp` (FR-001, FR-008) and declare the export, its options and its report in `include/midigenesis/export/lane_export.h`

## Phase 3: User Story 1 - One file for the DAW set

**Independent test**: the first task of this phase.

- [ ] T002 [US1] Write `tests/core_standalone/lane_export_check.cpp` (`core.lane_export`): the 16 part names of the current songs, drum groups, 30 parts, doubled notes, competing controllers, empty lanes, note balance (FR-001 to FR-008)
- [ ] T003 [US1] Write `tests/cmake/lanes_export.cmake` (`cli.lanes.export`): the file read by the independent reader, the report, refusals, the song unchanged, `midi-export` bytes unchanged (FR-001, FR-004, FR-005, FR-010)
- [ ] T004 [US1] Implement placing, joining and report in `src/export/lane_export.cpp` (FR-001 to FR-008)
- [ ] T005 [US1] Implement `lanes export` in `src/cli/lanes_cli.cpp` (FR-009, FR-010)
- [ ] T006 [US1] Implement the tool `export.lanes` in `src/mcp/tools/export_tools.cpp` and extend `tests/unit/test_mcp_export.cpp` (FR-009)

## Phase 4: User Story 2 - Put a part where I want it

**Independent test**: the first task of this phase.

- [ ] T007 [US2] Extend both tests: assignment by name and number, unknown part and lane (FR-002, FR-010)
- [ ] T008 [US2] Implement the assignment in `src/export/lane_export.cpp` and `src/cli/lanes_cli.cpp` (FR-002)

## Phase 5: User Story 3 - Plan a song with more than 15 melodic tracks

**Independent test**: the first task of this phase.

- [ ] T009 [US3] Write `tests/core_standalone/mgl_repeat_channels_check.cpp` (`core.mgl_repeat_channels`): 20 tracks with and without the line, written form, plan as JSON (FR-011)
- [ ] T010 [US3] Add the header line to parser, writer, JSON form, schema and channel assignment in `src/mgl/`, and follow the statement in `src/core/validate.cpp` and
  `src/arrange/song_from_source.cpp` (FR-011)

## Phase 6: Polish

- [ ] T011 Describe it in `docs/cli/README.md` and `docs/lab/reference/production/lane-layouts.md`
- [ ] T012 Add rows to `tests/test-audit.tsv` and `docs/lab/engineering/gates/core-step-dropped-tests.tsv`
- [ ] T013 Compile `midigenesis`, `midigenesis_mcp`, `mg_core_tests`, `mg_qt_tests` without warnings
- [ ] T014 Run the new tests (left to the final test run)

## Dependencies

The stories follow in order. Within a story the test is written before the code. It needs MG-3539.

## Parallel example

The document can be written beside the code.

## Implementation strategy

User Story 1 is useful alone and comes first.
