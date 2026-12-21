# Tasks: bar levels, promises of a track and the scale

**Input**: design documents in `specs/1404-mg-1404-mgl-plan-and-diagnostics-musician-interact/`

**Tests**: written and compiled, not run; every run is deferred to the one full test run.

## Phase 1: User Story 1 (P1): the plan checks what a track promises

**Independent test**: a hit on 49 in bar 2 outside the declared kit, and a leap of 12 into bar 3 above a limit of 7: one warning each, with track and bar.

- [X] T001 [US1] Write the case promises in tests/core_standalone/mgl_heard_words_check.cpp: both warnings, a kept promise, chords, a rest, more than 20
  breaks, an exact and a locked note, the refusals, both written forms; register backlog.cap_0108.ac02_declare_intended_range_drum_map_lock in
  tests/mgl/CMakeLists.txt (FR-004, FR-006, SC-001)
- [X] T002 [US1] Add "tracks[].drum_map: note numbers 0 to 127, not empty. tracks[].max_leap: 1 to 127" to include/midigenesis/mgl/ast.h,
  src/mgl/parser.cpp, src/mgl/ast_json.cpp, src/mgl/schema.cpp, src/mgl/format.cpp and src/mgl/semantic.cpp (FR-004, FR-006)
- [X] T003 [US1] Write `trackPromiseDiagnostics` in src/mgl/directives.cpp, call it after the patches in src/mgl/compiler.cpp and register
  `mgl.compile.drum_map` and `mgl.compile.max_leap` in src/mgl/diagnostic_registry.cpp and src/mgl/diagnostic_census.cpp (FR-004)

## Phase 2: User Story 2 (P2): single bars get their own level

**Independent test**: the same plan with and without a level for bar 3: only bar 3 differs.

- [X] T004 [US2] Write the case bar_level in the same test: intensity, polyphony 1 and 2, drums, a held note, exact and locked notes, with ENERGY and a
  velocity curve, all other bars equal, the refusals; register backlog.cap_0108.ac01_control_attribute_bar_level (FR-001 to FR-003, SC-002)
- [X] T005 [US2] Add "sections[].levels[]: {from, to, intensity (optional), polyphony (optional)}; at least one of the two" to the same language files
  (FR-001, FR-006)
- [X] T006 [US2] Write `applyBarLevel` in src/mgl/directives.cpp and call it after ENERGY and the velocity curve in src/mgl/compiler.cpp (FR-002, FR-003)

## Phase 3: User Story 3 (P3): the scale has its own word

**Independent test**: key A minor and scale blues: both words are there after formatting, and the engines use A blues.

- [X] T007 [US3] Write the case scale in the same test: formatting, JSON, the notes, the numerals, a key change, the steps of MG-1409, an unknown scale;
  register backlog.cap_0108.ac03_separate_scale_vocabulary_key_mode (FR-005, FR-006)
- [X] T008 [US3] Add "scale: name of a known scale, kept as written" to the same language files and use it in src/mgl/arrangement.cpp, src/mgl/motif.cpp and
  the key map of src/mgl/compiler.cpp (FR-005, FR-006)

## Phase 4: Language record, shared with MG-1409, MG-1478, MG-1519 and MG-1465

- [X] T009 Add the items to src/mgl/grammar_export.cpp, src/mgl/coverage.cpp, tests/mgl/test_mgl_coverage.cpp and docs/mgl/grammar.md; the new
  files of grammar revision 4 are made by MG-1409 T007 (FR-006, FR-007, SC-003)

## Phase 5: Checks

- [X] T010 Compile the touched libraries, programs and tests, warnings as errors
- [x] T011 Run the tests (run deferred to the one full test run) (done: gate of 3175dfeb66, 2026-12-20, full Release suite 3084 of 3084 passed)

## Dependencies

The three stories are independent; T006 comes after MG-1519 and T008 after MG-1409. T009 after the code. Story 1 alone is already useful.

## Phase 6: Convergence

- [X] T012 Add a theme with DEVELOPMENT SEQUENTIAL to the case scale in tests/core_standalone/mgl_heard_words_check.cpp: every note is in the scale per FR-005 (partial)
- [X] T013 Give the finished song and its key signature the key of the plan, not the scale, in src/mgl/compiler.cpp, with checks in case scale per FR-005 (contradicts)
- [X] T014 One warning for the same drum note several times in a bar, with the number of times, in src/mgl/directives.cpp, with a check in case promises per FR-004 (partial)
- [X] T015 Add a scale of five notes to case scale, as analysis A2 asks (missing)

Ticked 2026-12-14: T001, T002, T003, T004, T005, T006, T007, T008, T009, T010, T012, T013, T014, T015 are compiled (build b41 of f1f8c27c2, exit 0), not run. The tasks that run tests stay open.
