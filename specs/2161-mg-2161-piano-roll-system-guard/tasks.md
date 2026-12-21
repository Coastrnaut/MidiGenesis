# Tasks: Drag refusal on a track change and engine overlaps

**Input**: design documents in `specs/2161-mg-2161-piano-roll-system-guard/`

**Tests**: written and compiled, not run; every run is deferred to the final test run.

## Phase 1: User Story 1 (P1)

- [X] T001 [US1] Add refuseGestureForTrackChange to src/gui/pianoroll_raster.h and src/gui/pianoroll_raster.cpp and call it from switchActiveTrack; keep the message in front of "Active track" (FR-001, FR-002, FR-003)
- [X] T002 [US1] Show no pointer hint while the left button is held in mouseMoveEvent, src/gui/pianoroll_raster.cpp (FR-003)
- [X] T003 [US1] Call it from LayeredRollEditor::refresh in src/gui/pianoroll_edit.cpp before the scene is replaced (FR-004)
- [X] T004 [US1] Write slot activeTrackChangeRefusesDrag in tests/gui/test_layered_roll_move.cpp and register backlog.cap_0529.ac01_refuse_drag_on_active_track_change in tests/qt/CMakeLists.txt
- [X] T009 [US1] Show the refusal text in the status bar of the Studio window, src/gui/studio_shell.cpp (FR-008)
- [X] T010 [US1] Write slot rollRefusalInTheStatusBar in tests/gui/test_studio_pages.cpp and register backlog.cap_0529.ac01_refusal_in_the_status_bar in tests/qt/CMakeLists.txt

## Phase 2: User Story 2 (P1)

- [X] T005 [US2] Write tests/core_standalone/engine_overlap_check.cpp with the list tests/fixtures/pianoroll/engine_same_pitch_overlaps.txt (FR-005, FR-006)
- [X] T006 [US2] Register backlog.cap_0529.ac02_no_same_pitch_overlaps_from_engines in tests/core/CMakeLists.txt with rows in tests/test-audit.tsv and docs/lab/engineering/gates/core-step-dropped-tests.tsv

## Phase 3: Checks

- [X] T007 Compile mg_gui, test_layered_roll_move and engine_overlap_check, warnings as errors
- [x] T008 Run the tests (deferred to the final test run). The list engine_same_pitch_overlaps.txt is empty on purpose: the first run names the engines that have overlaps, and they are then written into it; until then that test can fail (done: gate of 3175dfeb66, 2026-12-20, passed; the list was filled from the first run on 2026-12-14 and names 6 engines)

## Dependencies

T001 before T003 and T004. Story 2 is independent of story 1.
