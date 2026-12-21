# Tasks: a velocity curve for a section

**Input**: design documents in `specs/1519-mg-1519-exported-midi-or-package-musician-create-part-1--part-3/`

**Tests**: written and compiled, not run; every run is deferred to the one full test run.

## Phase 1: Foundation

- [X] T001 Add to a section in include/midigenesis/mgl/ast.h "velocity: whole number 1 to 127, the value in the first bar" and "velocity_to: the value in the
  last bar; needs `velocity`; unset = the same value"; read, write and check both in src/mgl/parser.cpp, src/mgl/ast_json.cpp, src/mgl/schema.cpp,
  src/mgl/format.cpp and src/mgl/semantic.cpp (FR-001, FR-007)

## Phase 2: User Story 1 (P1): the section grows as written

**Independent test**: a curve from 50 to 100 over eight bars; the mean velocity of every track in every bar is within one step of 50, 57, 64, ... 100.

- [X] T002 [US1] Write the case velocity_curve in tests/core_standalone/mgl_heard_words_check.cpp: every bar and track, the order of accents, accents that
  do not fit, one bar, an empty bar, ENERGY in the same section, a section without a curve, starts and pitches, an exact note and a locked note, the
  refusals, both written forms; register backlog.cap_0172.ac03_mgl_velocity_curve_realised in tests/mgl/CMakeLists.txt (FR-001 to FR-007, SC-001)
- [X] T003 [US1] Write `applyVelocityCurve` in src/mgl/directives.cpp (FR-002 to FR-004)
- [X] T004 [US1] Call it after ENERGY and before locked notes and patches in src/mgl/compiler.cpp (FR-005, FR-006)

## Phase 3: Language record, shared with MG-1409, MG-1478, MG-1465 and MG-1404

- [X] T005 Add the item to src/mgl/grammar_export.cpp, src/mgl/coverage.cpp, tests/mgl/test_mgl_coverage.cpp and docs/mgl/grammar.md; the new
  files of grammar revision 4 are made by MG-1409 T007 (FR-006, FR-007, SC-002)

## Phase 4: Checks

- [X] T006 Compile the touched libraries, programs and tests, warnings as errors
- [x] T007 Run the tests (run deferred to the one full test run) (done: gate of 3175dfeb66, 2026-12-20, full Release suite 3084 of 3084 passed)

## Dependencies

T001 before all others; T002 before T003 and T004; T005 after the code.

Ticked 2026-12-14: T001, T002, T003, T004, T005, T006 are compiled (build b41 of f1f8c27c2, exit 0), not run. The tasks that run tests stay open.
