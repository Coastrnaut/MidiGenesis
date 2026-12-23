# Tasks: Chord-tone-fit alarm in compiler diagnostics (MG-1960)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/chord-tone-fit.md

## Phase 1: Setup

- [x] T001 Create RESUME.md in specs/1960-mg-1960-mgl-plan-and-diagnostics-system-create-part-1-of-part-3/ (done, next, commands)

## Phase 2: Foundational

- [x] T002 Declare `kChordToneFitCode` ("mgl.compile.chord_tone_fit") and `std::optional<Diagnostic> chordToneFitAlarm(const std::string& genre, double ratio)` in include/midigenesis/mgl/compiler.h; implement in src/mgl/compiler.cpp: profile found, band `harmony.chord_tone_ratio` present, high < 1.00, ratio > high (strict) → note, path `/genre`, message per contracts/chord-tone-fit.md (three decimals)
- [x] T003 Add the registry row `mgl.compile.chord_tone_fit` (severity n, hint n, template, unreachable note naming chord_tone_fit_check) in src/mgl/diagnostic_registry.cpp

## Phase 3: User Story 1 - advisory note above the edge (P1)

**Independent test**: a GENRE pop plan with ratio 1.0 compiles with exactly one alarm note; notes equal to the compile without GENRE.

- [x] T004 [US1] In compileImpl (src/mgl/compiler.cpp) after a successful compile with doc.genre and a band edge below 1.00, compute analysis::computeMetrics on the composition, read the known `harmony.chord_tone_ratio`, append chordToneFitAlarm's note with the GENRE token location
- [x] T005 [US1] Write tests/mgl/chord_tone_fit_check.cpp: pop plan with chord-tone-only notes → 1 note with the words of FR-003, compile ok, notes identical to the same plan's compile with the note path removed (same composition bytes as a plan without the alarm)

## Phase 4: User Story 2 - no alarm where none is due (P1)

- [x] T006 [US2] In tests/mgl/chord_tone_fit_check.cpp: no GENRE, genre with edge 1.00, unknown genre band, ratio at the edge (helper with 0.97 for pop), ratio below the edge (helper 0.90) → no alarm; planted faults: a predicate that misses an above-edge ratio and one that alarms at the edge are both reported
- [x] T007 [US2] Register `mgl.chord_tone_fit_alarm` in tests/mgl/CMakeLists.txt (mg_test_program in mg_core_tests, PASS_REGULAR_EXPRESSION "chord_tone_fit_check: OK", TIMEOUT 300)

## Phase 5: Polish

- [x] T008 Reconfigure, build mg_core_tests and midigenesis through the token; regenerate catalogues with cmake/regen_generated.cmake; run `ctest -R "chord_tone_fit|mgl|genre|diagnostic"`; report any golden change
- [x] T009 Add the dropped-list row for mgl.chord_tone_fit_alarm in tests/governance/gate_core_step/core-step-dropped-tests.tsv; write evidence/run.md; delete RESUME.md

## Dependencies

T002 → T003, T004 → T005, T006 → T007 → T008 → T009. US2 shares the test file with US1 (sequential).

## Implementation strategy

MVP is US1 + US2 together (one helper, one test program).
