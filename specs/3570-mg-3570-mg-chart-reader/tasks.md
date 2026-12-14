# Tasks: MG Chart reader (.mgchart)

**Input**: specs/3570-mg-3570-mg-chart-reader/ (spec, plan, research, data-model, contracts)
**Tests**: requested (constitution V); written and compiled now, "written, not run" until the 1,000-feature run (BUILD-1000).

## Phase 1: Setup

- [X] T001 Add the fixture folder tests/fixtures/chart/ with industrial-035.mgchart and funk-002.mgchart (the delivered source.txt bytes, our own outputs)

## Phase 2: Foundational

- [X] T002 Declare Dialect, Span, Diagnostic, WrittenEvent, Control, Pattern, Use, Derive, Section, Layer and ChartDocument in include/midigenesis/mgl/chart.h ("bars 1..200", "BAR 1..64", "BARS 1..64", "unit and len must be above 0", "late= -50..50", "SWING 45..75", "tempo 20..400")
- [X] T003 [P] Python-equal text helpers (UTF-8 replacement decode, splitlines, Unicode split/strip, comment cut, int() literal, number(), float floor-div and modulo, %g) in src/mgl/chart_text.cpp with include/midigenesis/mgl/chart_text.h
- [X] T004 Dialect tables (lanes in order with track name, preview program, looseness; drum lanes; drum names and pitches; loudness letters; OLD part codes; RANGE) in src/mgl/chart_reader.cpp (preview programs and RANGE are not needed to read; they move to the expansion, MG-3571)

## Phase 3: User Story 1 - Read an industrial chart (P1)

Goal: the industrial 035 source reads into patterns, sections and occurrences with the builder's problem lines.
Independent test: core.chart_reader reads the 035 fixture and compares counts and problems.

- [X] T005 [US1] Header statements SONG TEMPO METRE SEED KEY SOUND LAYER and PART (lane assignment table) in src/mgl/chart_reader.cpp
- [X] T006 [US1] Pattern statements (PAT, copy with and without lane, options, BAR BARS CLEAR DROP, G M S A N, BEND DIP SWELL CC, PROGRAM note, PUMP, drum rows) with advance() and put() in src/mgl/chart_reader.cpp
- [X] T007 [US1] Section statements (SECTION, TEMPO, METRE, mute, comma lists, derived lanes, pattern uses with flags and options) in src/mgl/chart_reader.cpp
- [X] T008 [US1] Reading loop (comment cut, fences, END OF SONG, Bad and Python exception wording) in src/mgl/chart_reader.cpp
- [X] T009 [US1] Test: 035 fixture counts, a PART-form chart mapped to lanes with the note diagnostic, an unknown drum refused with the builder's wording, in tests/mgl/chart_reader_check.cpp (written, not run; run deferred to the final test run)

## Phase 4: User Story 2 - Funk and the lenient readings (P1)

Goal: funk-only statements and DECISIONS 12 and 14 read; industrial still refuses O in drum rows.
Independent test: core.chart_reader on funk-002 and three one-line charts.

- [X] T010 [US2] SWING (header and section), swing= and late=, h letters, funk drum names, PART refused, bracketed N chords, mark after M length, O in drum rows in src/mgl/chart_reader.cpp
- [X] T011 [US2] Test: funk-002 counts; each lenient reading accepted in funk, O refused in industrial, in tests/mgl/chart_reader_check.cpp (written, not run; run deferred to the final test run)

## Phase 5: User Story 3 - Stable identities (P2)

- [X] T012 [US3] Event IDs `<pattern>#<n>`, occurrence IDs `s<sec>.l<line>.p<pos>` and spans in src/mgl/chart_reader.cpp
- [X] T013 [US3] Test: two reads equal; a comment inserted above keeps IDs, in tests/mgl/chart_reader_check.cpp (written, not run; run deferred to the final test run)

## Phase 6: Polish

- [X] T014 Register core.chart_reader (mg_test_program in mg_core_tests) in tests/mgl/CMakeLists.txt
- [X] T015 Compile mg_core_mgl and the test object through cmake/build_token.cmake (-j 8, below normal, --target only); check the log shows chart_reader.cpp built (done 2026-12-14 00:10 EST: chart_text, chart_reader and chart_reader_check objects built, exit 0; log build/c3570-b1.log)

## Dependencies

T001-T004 before stories; US1 before US2 (same file); US3 after US1; T014-T015 last. [P]: T003 beside T002.
MVP: US1.

## Implementation notes (2026-12-14)

- Reference counts for the tests come from the builders' own reading of the fixtures: industrial 035 has 143 patterns,
  32 sections, 314 occurrences, 3598 written events and no problems; funk 002 has 47, 10, 153, 646 and no problems.
- Tests are written and compiled, not run (BUILD-1000); core.chart_reader runs in the one full test run.

## Phase 7: Convergence

- [X] T016 Give every statement (occurrence, section, control, layer, written event) its column span, not only patterns: a public statementSpan(document, line) in include/midigenesis/mgl/chart.h and src/mgl/chart_reader.cpp, with a test line in tests/mgl/chart_reader_check.cpp per FR-004 (partial)
