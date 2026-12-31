# Tasks: Marked music stays marked (MG-4340)

**Input**: Design documents from `specs/4340-mg-4340-private-edits/` and the shared contracts of `specs/4303-mg-4303-private-marks/`

**Tests**: required and written first. "PF": the patch `planted-4303-*.patch` that must make exactly this test fail; its log is named beside the tick.

## Phase 1: User Story 1 - moving and copying keeps it private (P1)

**Independent test**: `ctest -R "^private\.marks\.edits"`

- [X] T001 [US1] Test `private.marks.edits` in `tests/core_standalone/private_marks_edits_check.cpp`: at least 10 kinds of edit through the real editors; PF: a duplicate track isn't marked (reader tick00, 2026-12-24: private.marks.edits Passed, gate 2)
- [X] T002 [US1] Follow, copy and change functions in `include/midigenesis/core/private_marks.h` and `src/core/private_marks_follow.cpp` (reader tick00, 2026-12-24: include/midigenesis/core/private_marks.h:85-94, src/core/private_marks_follow.cpp:82)
- [X] T003 [US1] Call them for each new version in `src/workspace/service.cpp` and `src/gui/document.cpp` (reader tick00, 2026-12-24: src/workspace/service.cpp:355-377, src/gui/document.cpp:500, :535)
- [X] T004 [US1] Copies into another song in `src/arrange/song_from_source.cpp` and `src/gui/pianoroll_raster.cpp` (reader tick00, 2026-12-24: private.marks.other_song Passed, gate 2)

## Phase 2: User Story 3 - an AI answer can't change a marked part (P1)

- [X] T005 [US3] Test `private.answer` in `tests/core_standalone/private_answer_check.cpp`; PF: the store compares locks only (reader tick00, 2026-12-24: private.answer Passed, gate 2)
- [X] T006 [US3] Refuse such a version from an AI, role or assistant in `src/workspace/service.cpp`; an answer the person takes over is compared in the same way (reader tick00, 2026-12-24: src/workspace/service.cpp:381-386; private.answer, private.marks.actors Passed)

## Phase 3: User Story 2 - files keep the warning (P2)

- [X] T007 [US2] Tests `private.export.text` and `.import` in `tests/core_standalone/private_export_check.cpp`, `.cli` in `tests/cli/studio/private_routes_cli_check.cpp`, `.window` in `tests/gui/test_private_routes.cpp`; PF: the formatter drops the line (reader tick00, 2026-12-24: private.export.text, .import, .cli, .window Passed, gate 2)
- [X] T008 [US2] The fixed line in `src/mgl/format.cpp`, `src/mgl/decompiler.cpp`, `src/workspace/chart_project.cpp` and the chart export (reader tick00, 2026-12-24: src/mgl/format.cpp:495; private.export.text Passed)
- [X] T009 [US2] The message and the present marks in the export commands and the export window (reader tick00, 2026-12-24: src/gui/mainwindow.cpp:2590; private.export.cli, private.export.window Passed)
- [X] T010 [US2] The question at import in `src/workspace/midi_reimport.cpp`, its window and its command (reader tick00, 2026-12-24: src/workspace/midi_reimport.cpp:70-90, src/gui/mainwindow.cpp:2629-2642; private.export.import Passed)

## Phase 4: Closing

- [X] T011 Run these tests and the edit, export, chart and plan tests; name the logs here (reader tick00, 2026-12-24: .autonomy/evidence/MG-1807/20261224T082002Z/test-product.log, 100% passed)
- [x] T012 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: C:/GIT/MidiGenesis-tmp/spec-handover/MG-4340-plants-run-2026-12-24, six of seven red in results.tsv; export-cli red in planted-4303-export-cli-gapfix.log, test private.export.cli; code of 12-24) Apply each PF, run, name log and line here
- [X] T013 Converge: FR and SC with file and line or test (reader tick00, 2026-12-24: specs/4340-mg-4340-private-edits/converge.md)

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
