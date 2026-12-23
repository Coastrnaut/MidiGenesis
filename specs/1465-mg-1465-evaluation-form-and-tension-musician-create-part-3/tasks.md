# Tasks: controller curves per section

**Input**: design documents in `specs/1465-mg-1465-evaluation-form-and-tension-musician-create-part-3/`

**Tests**: written and compiled, not run; every run is deferred to the one full test run.

## Phase 1: Foundation

- [X] T001 Add "tracks[].overrides[].controllers[]: {controller 0 to 119, from 0 to 127, to 0 to 127 (optional)}; a controller at most once" to
  include/midigenesis/mgl/ast.h; read and write it in src/mgl/parser.cpp, src/mgl/ast_json.cpp, src/mgl/schema.cpp and src/mgl/format.cpp, and check it
  in src/mgl/arrangement.cpp (FR-001, FR-007)

## Phase 2: User Story 1 (P1): a sweep in one line

**Independent test**: a pad with controller 74 from 20 to 110 in BUILD; the events in the MIDI file start with 20 on the first beat, only rise and
reach 110 before BUILD ends.

- [X] T002 [US1] Write the case controller_curve in tests/core_standalone/mgl_heard_words_check.cpp, read from the exported file: up, down, one value, two
  sections, a section played twice, a very short section, a muted and a locked track, an exact event at the same beat, clearing, unchanged notes,
  the refusals, both written forms; register mgl.automation.cc_exported in tests/mgl/CMakeLists.txt (FR-001 to FR-007, SC-001)
- [X] T003 [US1] Write `controllerCurve` in src/mgl/directives.cpp (FR-002, FR-003)
- [X] T004 [US1] Write the curves of each section before the patches in src/mgl/compiler.cpp, not for locked tracks (FR-004 to FR-006)

## Phase 3: Language record, shared with MG-1409, MG-1478, MG-1519 and MG-1404

- [X] T005 Add the item to src/mgl/grammar_export.cpp, src/mgl/coverage.cpp, tests/mgl/test_mgl_coverage.cpp and docs/mgl/grammar.md; the new
  files of grammar revision 4 are made by MG-1409 T007 (FR-006, FR-007, SC-002)

## Phase 4: Checks

- [X] T006 Compile the touched libraries, programs and tests, warnings as errors
- [X] T007 Run the tests (run deferred to the one full test run) (met: mgl.automation.cc_exported passed in the gate on 2545c2dbc6, judged by the independent reader 2026-12-23)

## Dependencies

T001 before all others; T002 before T003 and T004; T005 after the code.

Ticked 2026-12-14: T001, T002, T003, T004, T005, T006 are compiled (build b41 of f1f8c27c2, exit 0), not run. The tasks that run tests stay open.
