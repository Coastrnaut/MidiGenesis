# Tasks: move a motif by scale steps

**Input**: design documents in `specs/1409-mg-1409-mgl-plan-and-diagnostics-musician-persist-part-4/`

**Tests**: written and compiled, not run; every run is deferred to the one full test run.

## Phase 1: Foundation (blocks both stories)

- [X] T001 Add `diatonic` and "steps: whole number, -127 to 127 (0 allowed); needed by `diatonic`, refused for the others" to MotifTransform in
  include/midigenesis/mgl/ast.h, and read, write and check it in src/mgl/parser.cpp, src/mgl/ast_json.cpp, src/mgl/schema.cpp and src/mgl/format.cpp
  (FR-001, FR-005)

## Phase 2: User Story 1 (P1): the motif moves inside the key

**Independent test**: C5 E5 G5 moved by 1 is D5 F5 A5, by -1 it is B4 D5 F5.

- [X] T002 [US1] Write the cases diatonic and round_trip in tests/core_standalone/mgl_heard_words_check.cpp: both directions, 0, a note outside the scale,
  a plan without a key, a scale with five notes, the lengths and rests, the MIDI range; register mgl.motif.diatonic_transpose in
  tests/mgl/CMakeLists.txt (FR-001, FR-002, FR-005)
- [X] T003 [US1] Move the notes by scale steps in src/mgl/motif.cpp and describe the move in words (FR-001, FR-002)

## Phase 3: User Story 2 (P2): the plan check names notes that leave the key

**Independent test**: C5 E5 G5 moved by two semitones gives one warning that names F#5.

- [X] T004 [US2] Write the case out_of_key in the same test: the named note, an octave, two moves that cancel, a key change, a note outside before, more than
  eight notes, one warning for a theme used twice (FR-003)
- [X] T005 [US2] Give the warning `mgl.motif.out_of_key` in src/mgl/motif.cpp, switched on by src/mgl/compiler.cpp and src/mgl/preview.cpp only, and
  register it in src/mgl/diagnostic_registry.cpp and src/mgl/diagnostic_census.cpp (FR-003)

## Phase 4: Language record, shared with MG-1478, MG-1519, MG-1465 and MG-1404

- [X] T006 Add the word to src/mgl/grammar_export.cpp, src/mgl/coverage.cpp, tests/mgl/test_mgl_coverage.cpp and docs/mgl/grammar.md (FR-005)
- [X] T007 Make grammar revision 4 for all new words at once: schema, grammar files, digests, frozen copy of revision 4, records in
  tests/r6/mgl/versions; revisions 1 to 3 stay (FR-004, SC-002). Made in e796ad7cfe with the frozen copy `mgl-1.r4.grammar.json`;
  `core.r6_mgl_grammar_export`, `governance.r6_mgl_grammar_fresh` and `governance.r6_mgl_grammar_diff` passed in the full gate run 20261222T152728Z (evidence of MG-1807, revision c80b3955bc, Release, 3856 tests, 0 failed, 8 skipped).
  Still so: the `commit` field of the record of revision 4 says "PENDING"; its sha256 is the true one.

## Phase 5: Checks

- [X] T008 Compile the touched libraries, programs and tests, warnings as errors
- [X] T009 Run the tests (`mgl.motif.diatonic_transpose` and `mgl.motif.out_of_key_named` passed in the full gate run 20261222T152728Z (evidence of MG-1807, revision c80b3955bc, Release, 3856 tests, 0 failed, 8 skipped))

## Dependencies

T001 before all others; T002 before T003; T004 before T005; T007 after the code of the five features. Story 1 alone is already useful.

## State on 2026-12-13, 03:10 EST (for whoever goes on)

Done: the code of MG-1409, 1478, 1519, 1465 and 1404, integ/build-1000 merged, grammar revision 4 and schema revision 6 with the generated
grammar, schema, coverage and reference texts. No test was run. The last full build that ended (b39) had one error, in
tests/unit/test_mgl_coverage.cpp; it is fixed in be305b78a. Build b40 of the merged head was running: log
C:/GIT/MidiGenesis-tmp/b1000-e-b40.log, its last line is "exit N".

Next, in this order:

1. Read b40. After exit 0 tick the compiled tasks of MG-1409, 1478, 1519, 1465, 1404, 1518, 1604 (amendment), 3551, 2169, 3076, 1633, 1614,
   2495, 1602, 1819, 2161, 1562 and 2234. Tasks that say "run the tests" stay open.
2. The recorded MIDI hash of r6-example-heard-words in tests/r6/mgl/versions-v2/manifest.json is older than MG-1404 T013 and is WRONG. Copy
   the new command line tool out and run, from the worktree, `python -I C:/GIT/MidiGenesis-tmp/b1000-e-records.py --b <tool>`. Then put the
   sha of the records commit in place of PENDING in both manifests.
3. Compare the output of `midigenesis mgl schema`, `grammar --json`, `grammar`, `coverage` and `examples` with the committed files.
4. Regenerate resources/mgl/diagnostics.json and its sha256 in resources/MANIFEST.json (MG-1518 T017), and
   tests/resources/generated/mcp/tool-catalog.md with `midigenesis_mcp --print-catalog`.
5. The table docs mgl-diagnostic-quality.md is written by a test program, so it waits for the final test run.

Ticked 2026-12-14: T001, T002, T003, T004, T005, T006, T008 are compiled (build b41 of f1f8c27c2, exit 0), not run. The tasks that run tests stay open.
