# Tasks: ABC octave clefs, header value places and large files (MG-4064)

**Input**: specs/4064-mg-4064-abc-voice-clef-octave/ (spec.md, plan.md, research.md, data-model.md,
contracts/abc-clef-header-size.md, quickstart.md)

**Tests**: requested by the spec (FR-007): one core case and one command-line test, with planted faults.

## Phase 1: Setup

- [x] T001 Goldens: list committed `.abc` inputs and ABC strings in tests/core_standalone/note_import_check.cpp and tests/cli/mgl_import.cmake (drop paths with "holdout"); expected: none has a `V:` word ending in `+8`/`-8`, none is above 1 MiB, none is refused by a header check today. Record the result in a tasks.md note (plan §Goldens)
  Note: Done 2026-12-22 (read only): no committed .abc file under tests/; no ABC string outside the new MG-4064 cases has a V: word ending in +8/-8 or a refused header value; every ABC string is far below 1 MiB.

## Phase 2: User Story 1 - An octave clef never shifts the song silently (P1)

**Goal**: any `V:` word ending in `+8` or `-8` is refused with its line. **Independent Test**: T003 cases (a)-(c), T007.

- [ ] T002 [US1] In src/mgl/abc_reader.cpp voice(): before the option checks, refuse a word whose lower-case form ends in "+8" or "-8" (with or without "clef=") with refuse("'" + word + "' changes the octave the voice sounds in and is not supported"); leave isLayoutWord and the other options unchanged
- [ ] T003 [US1] Add checkOctaveClefAndHeaderPlace() to tests/core_standalone/note_import_check.cpp, called from MG_TEST_MAIN: (a) `V:1 treble-8`, `V:1 clef=treble-8`, `V:1 bass+8`, `V:1 treble+8`, `V:1 Treble-8`: each refused, message has "changes the octave" and the `V:` line, no song; (b) `V:1 treble` and `V:1 clef=bass`: imported, the same plan text as the tune without V: words; (c) planted `bare-octave-ignored`: an accepted result (ok, plan present) given to the octave verdict fails

## Phase 3: User Story 2 - A refused header value names its line (P2)

**Goal**: header refusals carry the place of their field. **Independent Test**: T005 cases (d)-(f), T007.

- [ ] T004 [US2] Add `SourcePlace meterPlace, tempoPlace, keyPlace, ppqPlace;` to NoteTable in src/mgl/note_table.h ("ABC: the place of the `M:`, `Q:`, `K:` field in the header (ppqPlace empty, the ppq is fixed); note list: labels "/meter", "/tempo", "/key", "/ppq"; empty when the field is absent"); set them in src/mgl/abc_reader.cpp header fields (here() at M:, Q:, K: outside the tune) and in readNoteList in src/mgl/note_import.cpp (labels "/meter", "/tempo", "/key", "/ppq" when present); in buildSong, when `fromJson(plan)` or `buildTimeline` refuses, put the place in front of each diagnostic whose path starts "/meters", "/tempos", "/key" or "/ppq" with addPlace (a small headerPlace(table, path) beside placeOf)
- [ ] T005 [US2] In tests/core_standalone/note_import_check.cpp checkOctaveClefAndHeaderPlace(): (d) ABC `M:4/3` on line 3: refused and the message starts "line 3"; (e) note list `"meter":[4,3]`: refused and the message starts "/meter"; (e2) note list `"tempo": 0` (or the first value the plan's tempo check refuses, found by reading it; recorded in the task note): refused by that check and the message starts "/tempo"; (f) planted `header-without-place`: the old message (no place) given to the place verdict fails

## Phase 4: User Story 3 - A file above the limit is refused before it is read (P3)

**Goal**: size checked first. **Independent Test**: T007 size steps.

- [ ] T006 [US3] In src/cli/mgl_cli.cpp cmdImport: after the format check and before readInput, read the file size (std::filesystem::file_size; on error leave it to readInput); when above `mgl::LoadLimits{}.maxBytes` print "error: <file>: the input is <n> bytes; limit is <max>" and return code(CliExit::Validation) (4), writing nothing

## Phase 5: Command-line test (US1, US2, US3)

- [ ] T007 [US1] [US2] [US3] Write tests/cli/mgl_import_abc_clef.cmake (pattern of tests/cli/mgl_import.cmake): `V:1 treble-8` on line 6 and `V:1 clef=treble-8`: exit 4, "line 6" and "changes the octave", no --out file; `V:1 treble`: exit 0; `M:4/3` on line 3: exit 4, "line 3"; `"meter":[4,3]` note list: exit 4, "/meter"; a 2 MiB `.abc` file written by the script: exit 4, "the input is 2097152 bytes; limit is 1048576", no --out file; a file of exactly 1048576 bytes: its output has no "limit is 1048576"; planted `bare-octave-ignored`: the verdict function given exit 0 fails; print "mgl_import_abc_clef: OK"
- [ ] T008 Register `cli.mgl_import_abc_clef_octave` in tests/mgl/CMakeLists.txt beside cli.mgl_import (`-DEXE=$<TARGET_FILE:midigenesis>`, `-DDIR=${MG_MGL_OUT}/import_abc_clef`, PASS_REGULAR_EXPRESSION "mgl_import_abc_clef: OK", TIMEOUT 120)

## Phase 6: Polish

- [ ] T009 [P] docs/mgl/README.md `import` paragraph: one sentence each for octave clefs (refused in both spellings), header places, and the size check before reading; name contracts/abc-clef-header-size.md
- [ ] T010 Build mg_core_tests and midigenesis through the build token (targets only); run `^(backlog\.cap_0220\.ac01_abc_json_import_via_mgl|cli\.mgl_import|cli\.mgl_import_abc_clef_octave)$` and the touched-area regex `mgl_import|note_import|abc|cli\.mgl` through the test token; plant the product fault once (the octave check in voice() switched off), see both new checks fail, restore, rebuild, rerun; run governance.r6_test_honesty and add an honesty entry if it asks; record outcomes in tasks.md notes

## Dependencies

T001 -> T002 -> T003; T004 -> T005; T006; then T007 -> T008 -> T009 [P] -> T010. US1, US2 and US3 touch different
functions and can be done in any order; T007 needs all three.

## Parallel Example

T009 (doc) beside T003/T005 (different files).

## Implementation Strategy

MVP is US1 (T002, T003). US2 and US3 follow; one build and one test run at the end (T010).
