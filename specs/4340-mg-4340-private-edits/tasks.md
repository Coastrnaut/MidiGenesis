# Tasks: Marked music stays marked (MG-4340)

**Input**: Design documents from `specs/4340-mg-4340-private-edits/` and the shared contracts of `specs/4303-mg-4303-private-marks/`

**Tests**: required and written first. "PF": the patch `planted-4303-*.patch` that must make exactly this test fail; its log is named beside the tick.

## Phase 1: User Story 1 - moving and copying keeps it private (P1)

**Independent test**: `ctest -R "^private\.marks\.edits"`

- [ ] T001 [US1] Test `private.marks.edits` in `tests/core_standalone/private_marks_edits_check.cpp`: at least 10 kinds of edit through the real editors; PF: a duplicate track isn't marked
- [ ] T002 [US1] Follow, copy and change functions in `include/midigenesis/core/private_marks.h` and `src/core/private_marks_follow.cpp`
- [ ] T003 [US1] Call them for each new version in `src/workspace/service.cpp` and `src/gui/document.cpp`
- [ ] T004 [US1] Copies into another song in `src/arrange/song_from_source.cpp` and `src/gui/pianoroll_raster.cpp`

## Phase 2: User Story 3 - an AI answer can't change a marked part (P1)

- [ ] T005 [US3] Test `private.answer` in `tests/core_standalone/private_answer_check.cpp`; PF: the store compares locks only
- [ ] T006 [US3] Refuse such a version from an AI, role or assistant in `src/workspace/service.cpp`; an answer the person takes over is compared in the same way

## Phase 3: User Story 2 - files keep the warning (P2)

- [ ] T007 [US2] Tests `private.export.text` and `.import` in `tests/core_standalone/private_export_check.cpp`, `.cli` in `tests/cli/studio/private_routes_cli_check.cpp`, `.window` in `tests/gui/test_private_routes.cpp`; PF: the formatter drops the line
- [ ] T008 [US2] The fixed line in `src/mgl/format.cpp`, `src/mgl/decompiler.cpp`, `src/workspace/chart_project.cpp` and the chart export
- [ ] T009 [US2] The message and the present marks in the export commands and the export window
- [ ] T010 [US2] The question at import in `src/workspace/midi_reimport.cpp`, its window and its command

## Phase 4: Closing

- [ ] T011 Run these tests and the edit, export, chart and plan tests; name the logs here
- [ ] T012 Apply each PF, run, name log and line here
- [ ] T013 Converge: FR and SC with file and line or test

**Dependencies**: MG-4303 first; T002 before T003 to T006.

## Coverage

| Item | Tasks | Test |
|---|---|---|
| FR-001, FR-002, FR-003, SC-001 | T001 to T004 | `private.marks.edits`, `private.marks.other_song` |
| FR-004, FR-005, SC-002 | T007 to T009 | `private.export.text`, `private.export.cli`, `private.export.window`, `private.export.rescued` |
| FR-006 | T010 | `private.export.import`, `private.export.window` |
| FR-007 | T005, T006 | `private.answer` |
| FR-008 | T011 | `private.marks.old`, existing tests |
| SC-003 | T012 | logs |
