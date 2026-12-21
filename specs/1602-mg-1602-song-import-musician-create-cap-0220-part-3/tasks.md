# Tasks: Estimate sections and chords of an imported MIDI file

**Input**: design documents in `specs/1602-mg-1602-song-import-musician-create-cap-0220-part-3/`

**Tests**: written and compiled, not run; every run is deferred to the final test run.

## Phase 1: Foundation

- [X] T001 Add the mark to ChordEvent in include/midigenesis/core/score.h and src/core/score.cpp, written only when true (FR-005, SC-003)

## Phase 2: User Story 1 (P1)

- [X] T002 [US1] Write estimateImportedForm in src/analysis/import_estimate.cpp and its header (FR-002, FR-003, FR-004, FR-008)
- [X] T003 [US1] Call it from openSong, with the report lines, and offer --estimate in src/cli_ws/ws_cli.cpp (FR-001, FR-007, FR-009)
- [X] T004 [US1] Add the check box to src/gui/develop_idea_panel.cpp, with its row in the capability map (FR-009)
- [X] T005 [US1] Write the case estimate in tests/core_standalone/song_open_check.cpp and register backlog.cap_0220.ac03_import_sections_and_chord_map

## Phase 3: User Story 2 (P1)

- [X] T006 [US2] Clear the mark in src/generators/edit.cpp and allow the same symbol for an estimated chord in src/arrange/harmony_lane.cpp (FR-006)
- [X] T007 [US2] Show the mark in harmony_lane.cpp, editors.cpp, version_diff.cpp, song_tools.cpp and context_scope.cpp (FR-005)
- [X] T008 [US2] Write tests/gui/test_import_estimate.cpp and register backlog.mg_1602.studio_estimates_on_request

## Phase 4: Checks

- [X] T009 Compile the touched libraries and tests, warnings as errors
- [x] T010 Run the tests (run deferred to the final test run) (done: gate of 3175dfeb66, 2026-12-20, full Release suite 3084 of 3084 passed)

## Dependencies

In order.
