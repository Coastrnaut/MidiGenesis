# Tasks: MG-1606 one-track MIDI file opens as separate parts, or says what it could not separate

**CTest regex**: `^backlog\.cap_0221\.ac01_separate_format_0_midi_import_track$`
**Area regex** (cycle-time rule 2b, touched src/midi, src/workspace): `^(backlog\.cap_0220|backlog\.cap_0593|backlog\.cap_0236|backlog\.mg_3525|backlog\.mg_1604|backlog\.mg_3550|core\.midi_format|core\.workspace_legacy_import_standalone|backlog\.cap_0222)`
(plus `ctest --preset agent-ninja-product` because tests/ and CMake files change).

**Planted faults** (each local, uncommitted, reverted before any commit; each must make the new test fail):
- `planted-one-part`: in src/midi/smf.cpp pass 2 use `byChannel[0]` for every channel event (all channels in one part, no flag) -> the 3-part check fails. This is the ledger fail text.
- `planted-no-flag`: skip the instrument-change push in smf.cpp -> the 1-warning check fails.
- `planted-same-instrument-flagged`: drop the `value != current` condition -> the change-back-to-same case gives a warning and the 0-warning check fails.
- `planted-summed`: leave legacy_import.cpp on `isPlausibilityWarning` -> the legacy-read line check (`import.channel_instrument_change at track 1 tick ...`) fails because the code is printed as `x1`.

## Phase 1: Setup

- [x] T001 (independent reader: yes, as overtaken, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d: merged and built in gate 32) Merge main into the slot branch; build Release with the build token (`cmake -P cmake/msvc_env.cmake -- cmake -P cmake/build_token.cmake -- cmake --build --preset agent-ninja-release`)

## Phase 2: Foundational

- [X] T002 Add `inline constexpr const char* kChannelInstrumentChange = "import.channel_instrument_change";` and `bool isPlacedImportWarning(const std::string& code);` (plausibility codes plus the new code) to include/midigenesis/midi/smf.h next to `isPlausibilityWarning` (line 166), with a one-line MG-1606 comment
- [X] T003 Define `isPlacedImportWarning` in src/midi/smf.cpp after `isPlausibilityWarning` (line 1013)

## Phase 3: User Story 1 - One part per instrument (P1)

**Independent test**: a three-channel format 0 file gives 3 parts with roles piano, bass, drums.

- [X] T004 [US1] In tests/core_standalone/song_open_check.cpp add `int format0Split()` and dispatch `name == "format0_split"`: build `SmfFile f; f.format = 0;` with one RawTrack named "Song" holding notes on channel 0 (program 0 at tick 0), channel 1 (program 33 at tick 0) and channel 9; open with `openSong`; CHECK 3 parts with `sourceChannel` 0, 1, 9, roles Piano, Bass, Drums, names "Song ch1", "Song ch2", "Song ch10"; CHECK every written note (pitch, start, length) is in exactly one part; print `song_open_check: format0_split OK`
- [X] T005 [US1] Register `add_test(NAME backlog.cap_0221.ac01_separate_format_0_midi_import_track COMMAND mg_core_tests song_open_check format0_split)` in tests/workspace_import.cmake and add it to the `set_tests_properties` list there (TIMEOUT 120, PASS_REGULAR_EXPRESSION `song_open_check: [a-z_]+ OK`)

## Phase 4: User Story 2 - What could not be separated is said (P1)

**Independent test**: one mid-song change gives exactly one placed warning; none gives none; the song bytes are unchanged.

- [X] T006 [US2] In src/midi/smf.cpp, in the `for (auto& [ch, tr] : byChannel)` loop (line 952) before `tr.sortEvents()`: if the part has notes, let `first` = earliest note start and `current = tr.program`; walk its ProgramChange controls in tick order; for each with `tick > first` and `value != current` push `{kChannelInstrumentChange, "channel <ch+1> changes instrument; its notes stay in one part", static_cast<int>(ti), tick, "instrument <current+1> -> <value+1>"}`; set `current = value` for every change. Rule (data-model.md): "changes before the first note set the current instrument silently. Parts without notes give no warning."
- [X] T007 [US2] In src/workspace/legacy_import.cpp lines 160 and 162 replace `midi::isPlausibilityWarning` with `midi::isPlacedImportWarning` (one line each via `describeImportWarning`, not summed)
- [X] T008 [US2] Extend `format0Split()`: (a) channel 0 changes to program 48 at bar 9 after its notes started -> exactly 1 `kChannelInstrumentChange` warning with track 0, the tick, value `instrument 1 -> 49`; the part keeps all notes; (b) a change back to the same program and changes before the first note -> 0 warnings; (c) a format 1 file with the same mid-song change on one track -> 1 warning; (d) the score is untouched: the part keeps its ProgramChange control at the change tick with value 48, `tr.program` stays 0, and `projectText` of the song has no `instrument_change` text (FR-005; the unchanged bytes of existing fixtures are held by the area regex); (e) `readLegacy` of the file written to a ScopedTempDir gives a warning line starting `import.channel_instrument_change at track 1 tick `
- [x] T009 [P] [US2] (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d; note: written as a paragraph, docs/cli/README.md:3516-3519, not as a table row) Add the row `| import.channel_instrument_change | a channel changes to another instrument after its first note; its notes stay in one part |` to the table in docs/cli/README.md:2801-2806 and name it in the section text as MG-1606

## Phase 5: Polish

- [x] T010 (independent reader: C:/GIT/MidiGenesis-tmp/closeout/reads-494-b.md, sha256 edaf57e0d3; gate 38, run 20261231T112840Z, no. 5720 and 4120 Passed) Run the CTest regex, the area regex and `ctest --preset agent-ninja-product` through the test token; apply each planted fault in turn, confirm the new test fails, revert, confirm it passes (decision 494: judged by the reader's report reads-494-b.md; no red run seen)
- [x] T011 (a text; independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d: converge.md reports per requirement and names the studio split) Report per FR; note the studio display split (src/gui/mainwindow.cpp:2223) for the studio window slot

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006 -> T007 -> T008 -> T010 -> T011; T009 parallel to T006-T008 (docs only).

## Strategy

MVP is US1 (T001-T005: the test of the existing split). Then US2. Estimate about 2 h; no split beyond the studio display. Offline; no provider call
or spend; no stored field; stored projects replay unchanged.

## Phase 6: Convergence

- [X] T012 Run the person's way through the real binary: `midigenesis_ws import` of a made-up format 0 file with and without a mid-song change (text and `--json`), the parts named in the exported song, and a compose killed after the import with the song checked after the restart, in tests/cli/ws_paths/midi_import_part_e2e.cmake registered as `cli.g16_midi_import_e2e` per FR-004 (missing)
- [X] T013 Test several changes on one channel (one warning each), a drum-kit change on channel 10, and a channel with only controllers (no warning) in tests/core_standalone/song_open_check.cpp per Edge Cases (partial)
