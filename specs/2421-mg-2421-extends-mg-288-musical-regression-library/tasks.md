# Tasks: MG-2421 Declared exceptions survive a song.mid round trip (extends MG-288)

**Input**: design documents in `specs/2421-mg-2421-extends-mg-288-musical-regression-library/`
**Tests**: requested (FR-005, CTest `backlog.r8_148.ac01`).

## Phase 1: Setup

- [ ] T001 Read src/midi/song_marks.cpp (addSongMarks, isSongMark, readChordMarks), the import call site in src/midi/smf.cpp and the MG-288 exception cases in tests/support/regression_library.h and tests/tools/regression_tool.cpp

## Phase 2: Foundational

- [ ] T002 Declare `void readDeclarationMarks(const SmfFile& f, Composition& c, ImportReport& report);` in include/midigenesis/midi/song_marks.h and add the `mg:declare <name> <value>` line to its header comment ("first track, tick 0; name tensions|swing|style; value 1..64 characters, no control characters")

## Phase 3: User Story 1 (P1) MVP

**Independent test**: `backlog.r8_148.ac01` prints `mg2421_declared_exception_roundtrip_check: OK` and the planted fault `caught`.

- [ ] T003 [US1] Write tests/core_standalone/mg2421_declared_exception_roundtrip_check.cpp first: for exception.ninths_declared, exception.swung_declared, exception.straight_eighths, exception.ninths_undeclared, exception.swung_undeclared, exception.power_riff and the power riff with style "electronic", export `compositionToSmf` + `addSongMarks` + `writeSmf`, read back with `readSmf` + `smfToComposition`; compare the three `analysis.*` declarations; recompute the planned-ninths, swing and power-riff verdicts (same rules as regression_tool) on the re-imported songs and require PASS; check a song without declarations writes no `mg:declare` event and an export without marks is byte-identical before and after the change (no declaration event present); check an unknown name, an empty value, a 65-character value and a duplicate give `import.declaration_text_ignored` / keep the first; planted fault: strip every `mg:declare` event from the file before import and require the ninths and swing verdicts to fail
- [ ] T004 [US1] Register `backlog.r8_148.ac01` (program `mg2421_declared_exception_roundtrip_check` on mg_core_tests, links mg_core, PASS_REGULAR_EXPRESSION `mg2421_declared_exception_roundtrip_check: OK`, TIMEOUT 300) in tests/privacy_provider_r7.cmake and add its sorted row to tests/governance/gate_core_step/core-step-dropped-tests.tsv
- [ ] T005 [US1] In src/midi/song_marks.cpp: `kDeclare = "mg:declare "`; addSongMarks writes, after the chord marks, one text event at tick 0 in the first track for each present metadata key in the order analysis.tensions, analysis.swing, analysis.style; isSongMark also matches kDeclare; readDeclarationMarks applies valid marks (first wins) and warns `import.declaration_text_ignored` for the rest
- [ ] T006 [US1] Call readDeclarationMarks next to readChordMarks in src/midi/smf.cpp smfToComposition
- [ ] T007 [US1] Build mg_core_tests through the build token; run `^(backlog\.r8_148\.ac01|core\.regression_library|backlog\.cap_017[37]\..*|core\.midi_round_trip_examples)$` through the test token

## Phase 4: Polish

- [ ] T008 Remove RESUME.md in the last commit of MG-2421

## Dependencies

T001 → T002 → T003 → T004 → T005 → T006 → T007 → T008.
