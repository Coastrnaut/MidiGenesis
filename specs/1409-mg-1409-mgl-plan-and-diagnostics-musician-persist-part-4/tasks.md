# Tasks: move a motif by scale steps

**Input**: design documents in `specs/1409-mg-1409-mgl-plan-and-diagnostics-musician-persist-part-4/`

**Tests**: written and compiled, not run; every run is deferred to the one full test run.

## Phase 1: Foundation (blocks both stories)

- [ ] T001 Add `diatonic` and "steps: whole number, -127 to 127 (0 allowed); needed by `diatonic`, refused for the others" to MotifTransform in
  include/midigenesis/mgl/ast.h, and read, write and check it in src/mgl/parser.cpp, src/mgl/ast_json.cpp, src/mgl/schema.cpp and src/mgl/format.cpp
  (FR-001, FR-005)

## Phase 2: User Story 1 (P1): the motif moves inside the key

**Independent test**: C5 E5 G5 moved by 1 is D5 F5 A5, by -1 it is B4 D5 F5.

- [ ] T002 [US1] Write the cases diatonic and round_trip in tests/core_standalone/mgl_heard_words_check.cpp: both directions, 0, a note outside the scale,
  a plan without a key, a scale with five notes, the lengths and rests, the MIDI range; register mgl.motif.diatonic_transpose in
  tests/mgl/CMakeLists.txt (FR-001, FR-002, FR-005)
- [ ] T003 [US1] Move the notes by scale steps in src/mgl/motif.cpp and describe the move in words (FR-001, FR-002)

## Phase 3: User Story 2 (P2): the plan check names notes that leave the key

**Independent test**: C5 E5 G5 moved by two semitones gives one warning that names F#5.

- [ ] T004 [US2] Write the case out_of_key in the same test: the named note, an octave, two moves that cancel, a key change, a note outside before, more than
  eight notes, one warning for a theme used twice (FR-003)
- [ ] T005 [US2] Give the warning `mgl.motif.out_of_key` in src/mgl/motif.cpp, switched on by src/mgl/compiler.cpp and src/mgl/preview.cpp only, and
  register it in src/mgl/diagnostic_registry.cpp and src/mgl/diagnostic_census.cpp (FR-003)

## Phase 4: Language record, shared with MG-1478, MG-1519, MG-1465 and MG-1404

- [ ] T006 Add the word to src/mgl/grammar_export.cpp, src/mgl/coverage.cpp, tests/mgl/test_mgl_coverage.cpp and docs/mgl/grammar.md (FR-005)
- [ ] T007 Make grammar revision 4 for all new words at once: schema, grammar files, digests, frozen copy of revision 4, records in
  tests/r6/mgl/versions; revisions 1 to 3 stay (FR-004, SC-002)

## Phase 5: Checks

- [ ] T008 Compile the touched libraries, programs and tests, warnings as errors
- [ ] T009 Run the tests (run deferred to the one full test run)

## Dependencies

T001 before all others; T002 before T003; T004 before T005; T007 after the code of the five features. Story 1 alone is already useful.
