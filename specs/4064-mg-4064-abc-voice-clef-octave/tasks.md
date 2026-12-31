# Tasks: ABC octave clefs, header value places and large files (MG-4064)

**Input**: specs/4064-mg-4064-abc-voice-clef-octave/ (spec.md, plan.md, research.md, data-model.md,
contracts/abc-clef-header-size.md, quickstart.md)

**Tests**: requested by the spec (FR-007): one core case and one command-line test, with planted faults.

## Phase 1: Setup

- [x] T001 Goldens: list committed `.abc` inputs and ABC strings in tests/core_standalone/note_import_check.cpp and tests/cli/mgl_import.cmake (drop paths with "holdout"); expected: none has a `V:` word ending in `+8`/`-8`, none is above 1 MiB, none is refused by a header check today. Record the result in a tasks.md note (plan §Goldens)
  Note: Done 2026-12-22 (read only): no committed .abc file under tests/; no ABC string outside the new MG-4064 cases has a V: word ending in +8/-8 or a refused header value; every ABC string is far below 1 MiB.

## Phase 2: User Story 1 - An octave clef never shifts the song silently (P1)

**Goal**: any `V:` word ending in `+8` or `-8` is refused with its line. **Independent Test**: T003 cases (a)-(c), T007.

- [x] T002 [US1] In src/mgl/abc_reader.cpp voice(): before the option checks, refuse a word whose lower-case form ends in "+8" or "-8" (with or without "clef=") with refuse("'" + word + "' changes the octave the voice sounds in and is not supported"); leave isLayoutWord and the other options unchanged
  Note: Done 2026-12-22: voice() refuses a word ending +8/-8 (bare or clef=) before the option checks. Built in q-try-9ad061f557 (integ/w1-batch-q-try, built by a77).
- [x] T003 [US1] Add checkOctaveClefAndHeaderPlace() to tests/core_standalone/note_import_check.cpp, called from MG_TEST_MAIN: (a) `V:1 treble-8`, `V:1 clef=treble-8`, `V:1 bass+8`, `V:1 treble+8`, `V:1 Treble-8`: each refused, message has "changes the octave" and the `V:` line, no song; (b) `V:1 treble` and `V:1 clef=bass`: imported, the same plan text as the tune without V: words; (c) planted `bare-octave-ignored`: an accepted result (ok, plan present) given to the octave verdict fails
  Note: Done 2026-12-22: checkOctaveClefAndHeaderPlace() (a) six spellings incl. bass-8, (b), (c); passes in backlog.cap_0220.ac01 from q-try-9ad061f557 (integ/w1-batch-q-try, built by a77).

## Phase 3: User Story 2 - A refused header value names its line (P2)

**Goal**: header refusals carry the place of their field. **Independent Test**: T005 cases (d)-(f), T007.

- [x] T004 [US2] Add `SourcePlace meterPlace, tempoPlace, keyPlace, ppqPlace;` to NoteTable in src/mgl/note_table.h ("ABC: the place of the `M:`, `Q:`, `K:` field in the header (ppqPlace empty, the ppq is fixed); note list: labels "/meter", "/tempo", "/key", "/ppq"; empty when the field is absent"); set them in src/mgl/abc_reader.cpp header fields (here() at M:, Q:, K: outside the tune) and in readNoteList in src/mgl/note_import.cpp (labels "/meter", "/tempo", "/key", "/ppq" when present); in buildSong, when `fromJson(plan)` or `buildTimeline` refuses, put the place in front of each diagnostic whose path starts "/meters", "/tempos", "/key" or "/ppq" with addPlace (a small headerPlace(table, path) beside placeOf)
  Note: Done 2026-12-22: NoteTable meterPlace/tempoPlace/keyPlace/ppqPlace; set at M:, Q:, K: and in readNoteList; placeHeader() in buildSong for /meters, /tempos, /key, /ppq.
- [x] T005 [US2] In tests/core_standalone/note_import_check.cpp checkOctaveClefAndHeaderPlace(): (d) ABC `M:4/3` on line 3: refused and the message starts "line 3"; (e) note list `"meter":[4,3]`: refused and the message starts "/meter"; (e2) note list `"tempo": 0` (or the first value the plan's tempo check refuses, found by reading it; recorded in the task note): refused by that check and the message starts "/tempo"; (f) planted `header-without-place`: the old message (no place) given to the place verdict fails
  Note: Done 2026-12-22: (d) M:4/3 line 3, (d2) ABC Q:1/4=2 line 4 (added for US2/2), (e) /meter, (e2) note-list tempo 0 refused by mgl.time.tempo_range (under 4 BPM, timeline.cpp:247) naming /tempo, (f) planted; all pass.

## Phase 4: User Story 3 - A file above the limit is refused before it is read (P3)

**Goal**: size checked first. **Independent Test**: T007 size steps.

- [x] T006 [US3] In src/cli/mgl_cli.cpp cmdImport: after the format check and before readInput, read the file size (std::filesystem::file_size; on error leave it to readInput); when above `mgl::LoadLimits{}.maxBytes` print "error: <file>: the input is <n> bytes; limit is <max>" and return code(CliExit::Validation) (4), writing nothing
  Note: Done 2026-12-22 with a correction: the refusal uses code mgl.schema.too_large and returns code(mgl::cliExitCode) = 4 (Parse); CliExit::Validation is 5, so the task's 'Validation (4)' was wrong. Printed as '<file>: error mgl.schema.too_large: the input is <n> bytes; limit is 1048576'.

## Phase 5: Command-line test (US1, US2, US3)

- [x] T007 [US1] [US2] [US3] Write tests/cli/mgl_import_abc_clef.cmake (pattern of tests/cli/mgl_import.cmake): `V:1 treble-8` on line 6 and `V:1 clef=treble-8`: exit 4, "line 6" and "changes the octave", no --out file; `V:1 treble`: exit 0; `M:4/3` on line 3: exit 4, "line 3"; `"meter":[4,3]` note list: exit 4, "/meter"; a 2 MiB `.abc` file written by the script: exit 4, "the input is 2097152 bytes; limit is 1048576", no --out file; a file of exactly 1048576 bytes: its output has no "limit is 1048576"; planted `bare-octave-ignored`: the verdict function given exit 0 fails; print "mgl_import_abc_clef: OK"
  Note: Done 2026-12-22 with a correction: M:4/3 and Q:1/4=2 exit 5, not 4 (mgl.time.* maps to Validation in src/mgl/exit_codes.cpp); the script expects 5. mgl_import_abc_clef: OK with the q-try-9ad061f557 (integ/w1-batch-q-try, built by a77) binaries and a writable work folder.
- [x] T008 Register `cli.mgl_import_abc_clef_octave` in tests/mgl/CMakeLists.txt beside cli.mgl_import (`-DEXE=$<TARGET_FILE:midigenesis>`, `-DDIR=${MG_MGL_OUT}/import_abc_clef`, PASS_REGULAR_EXPRESSION "mgl_import_abc_clef: OK", TIMEOUT 120)
  Note: Done 2026-12-22: registered as cli.mgl_import_abc_clef_octave; listed by ctest -N in q-try-9ad061f557 (integ/w1-batch-q-try, built by a77); the read-only folder blocks only its work folder.

## Phase 6: Polish

- [x] T009 [P] docs/mgl/README.md `import` paragraph: one sentence each for octave clefs (refused in both spellings), header places, and the size check before reading; name contracts/abc-clef-header-size.md
  Note: Done 2026-12-22: docs/mgl/README.md sentence naming contracts/abc-clef-header-size.md.
- [x] T010 Build mg_core_tests and midigenesis through the build token (targets only); run `^(backlog\.cap_0220\.ac01_abc_json_import_via_mgl|cli\.mgl_import|cli\.mgl_import_abc_clef_octave)$` and the touched-area regex `mgl_import|note_import|abc|cli\.mgl` through the test token; plant the product fault once (the octave check in voice() switched off), see both new checks fail, restore, rebuild, rerun; run governance.r6_test_honesty and add an honesty entry if it asks; record outcomes in tasks.md notes
  Note: Done 2026-12-22: clean run from q-try-9ad061f557 (backlog.cap_0220.ac01 passed; cli.mgl_import_abc_clef_octave passes with a writable work folder). Planted product fault (the octave check in voice() switched off, MG_PLANT_4064) in the slot-5 build of plant/recheck-import-1 92d62c1d3e (one temporary commit on 083f2c1e21 putting each fault behind an environment switch; never merged); logs plant_*.log: backlog.cap_0220.ac01 failed ('V:1 treble-8 was not refused at line 6') and cli.mgl_import_abc_clef_octave failed; with no switch all 4 passed. Honesty entry added at 083f2c1e21.

## Dependencies

T001 -> T002 -> T003; T004 -> T005; T006; then T007 -> T008 -> T009 [P] -> T010. US1, US2 and US3 touch different
functions and can be done in any order; T007 needs all three.

## Parallel Example

T009 (doc) beside T003/T005 (different files).

## Implementation Strategy

MVP is US1 (T002, T003). US2 and US3 follow; one build and one test run at the end (T010).

## Phase 7: Convergence

- [X] T011 (2026-12-30: cli.mgl_import_abc_clef_octave, with the file above 16 MiB, Passed in gate MG-1807 run 20261230T071838Z at 28eb1d3d34, test-product.log; red with the size check moved after the read: C:/GIT/MidiGenesis-tmp/group-logs/g11/plants/p4064-size-read-first-red.log) Make the 2 MiB command-line case prove the file is refused before its text is read: today the same message and exit 4 also come from importSong's own size check after the 16 MiB readInput (src/cli/mgl_cli.cpp:65), so removing the check at src/cli/mgl_cli.cpp:1072-1084 leaves cli.mgl_import_abc_clef_octave green; give the early refusal a mark the test can see (for example a hint "checked from the file size") or another observable difference, and plant its removal once per SC-004 and FR-004 (partial)
- [X] T012 (2026-12-30: the named cases stand in tests/core_standalone/note_import_check.cpp and tests/cli/mgl_import_abc_clef.cmake; backlog.cap_0220.ac01_abc_json_import_via_mgl and cli.mgl_import_abc_clef_octave Passed in the same log) Add the missing cases: a `K:` value refused by the plan's checks names the line (or record in the contract that the reader refuses every such value first, so none reaches the plan), note-list `/key` and `/ppq` places, `V:1 middle=c` and the other FR-002 layout words, a JSON note list above 1 MiB refused by size, and a missing file still reported as today per US2/AC2, FR-002, FR-003 and spec Edge Cases (partial)
