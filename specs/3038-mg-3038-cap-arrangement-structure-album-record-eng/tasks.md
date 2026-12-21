# Tasks: One album id wherever the album shows up (MG-3038)

**Input**: Design documents from `/specs/3038-mg-3038-cap-arrangement-structure-album-record-eng/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/, quickstart.md

**Tests**: named in the specification, one per acceptance criterion or more.
**Organization**: by user story.

## Phase 1: Setup

- [X] T001 Register the tests of the group in tests/cli/studio/reports/reports.cmake and include it from tests/CMakeLists.txt (shared by MG-2992, 3038, 3039, 3048, 3050)

## Phase 2: Foundational

- [X] T002 Add include/midigenesis/workspace/album_record.h and src/workspace/album_record.cpp: `albumRecord` (the album id is the workspace id) and `checkAlbumPlaces` (FR-001, FR-005)

## Phase 3: User Story 1 - The same id in every place

**Goal**: branches, run history and inspector show the album id
**Independent Test**: backlog.mg_3038.ac01_same_album_id, gui.album.inspector_album_id

- [X] T003 [US1] Show the album in `studio branch list` and `studio revision show` in src/cli/studio/studio_branch.cpp, only when an album exists (FR-002, FR-006)
- [X] T004 [US1] Show the album id in the run history in src/cli/studio/studio_auto.cpp and in the status line of src/gui/album_loop_panel.cpp (FR-004)
- [X] T005 [US1] Show album and album track in src/gui/context_inspector.cpp and test it as gui.album.inspector_album_id (FR-003)
- [X] T006 [US1] Write the test in tests/cli/studio/reports/album_record_check.cpp: an album run, all places, a song without an album unchanged

## Phase 4: User Story 2 - Check the places

**Goal**: a difference is reported with its place
**Independent Test**: backlog.mg_3038.ac01_other_album_id_refused

- [X] T007 [US2] Add `studio album record` (schema `mg.studio.album_record/1`) in src/cli/studio/studio_album_record.cpp (FR-005, FR-007)
- [X] T008 [US2] Write the test in tests/cli/studio/reports/album_record_check.cpp: another id, a missing id, a branch that is not among the places, no album

## Phase 5: Polish

- [X] T009 Regenerate the interface index, the command catalogue and reference, the parity report, scripts/experiments/studio.py and the dropped-test rows (tests/governance/gate_core_step/core-step-dropped-tests.tsv)
- [X] T010 Put the old behaviour back, show that the tests fail, restore it and record the result in quickstart.md

## Dependencies and order

Phase 1 and 2 first, then the stories in order; polish last. Story 2 needs story 1.

## Implementation strategy

The first story alone is usable (minimum version). Each later story adds to it without changing it.
