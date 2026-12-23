# Tasks: MG-4163 The MIDI checks see overlaps across tracks, notes past the end and tempo changes inside a bar

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/report-lines.md](contracts/report-lines.md)

**Tests**: requested (FR-007, SC-001..SC-004).

**CTest regex**:
`^(core\.midi_checks_seen|cli\.midi_checks_seen|core\.findings|core\.r6_smf_import_markers|backlog\.r8_469\..*|core\.large_song_path|governance\.r6_test_honesty)$`
(plus the Qt suite `test_midi` in the combined build, which checks `rep.warnings.empty()` on a format 0 file at line 66)

**Planted faults**:
- PF-1 (`core.midi_checks_seen`, AC-1): a stand-in check with the memory per track (today's rule) finds nothing on the overlap song; the test asserts that the product's warning count differs from it.
- PF-2 (`core.midi_checks_seen`, AC-2): a stand-in check that looks at note starts only finds no form.extra_bars on the ringing song; the test asserts that the product's finding count differs from it.
- PF-3 (`cli.midi_checks_seen`): each expected line is looked for in the command's output with that line removed, and must be missing there (the script fails on its own planted copy).

## Phase 1: Setup

- [X] T001 Read src/core/validate.cpp:76-133, src/analysis/findings.cpp:346-394, src/midi/smf.cpp:700-772 and 940-975, src/midi/song_open.cpp:60-75, src/cli/main.cpp:936-960, tests/core_standalone/mg2742_import_warnings_check.cpp (raw-event file pattern), tests/cli/mg2742/import_warnings.cmake

## Phase 2: Foundational

- [X] T002 Add `kTrackSplitByChannel = "import.track_split_by_channel"` and `kTempoInsideBar = "import.tempo_inside_bar"` to include/midigenesis/midi/song_open.h and list both in `isOpenNote` (src/midi/song_open.cpp:69-74)

## Phase 3: User Story 1 - overlaps across tracks (P1)

- [X] T003 [US1] In src/core/validate.cpp after the per-track loop (and only when `!opt.errorsOnly`): per channel other than kPercussionChannel, gather (start, track index, note) of tracks that are not muted, stable-sorted by start then track index; per pitch keep a map track index -> last end; for a note of track t, the first other track u (lowest index) whose last end > start gives Warning `score.overlap_across_tracks` "same key <name> on channel <c+1> sounds in tracks '<u>' and '<t>' at once; the first note-off ends both", trackId = t's id, noteId, tick = start; then raise t's end
- [X] T004 [US1] In tests/core_standalone/midi_checks_seen_check.cpp case `overlap`: tracks A, B on channel 0, A C4 0..1440, B C4 at 480 -> exactly one warning naming 'A' and 'B'; the same on channels 0 and 1 -> none; channel 9 drums -> none; B muted -> none; overlap inside A only -> score.overlap as today and no cross-track line; PF-1 stand-in (per-track memory) gives 0 on the first song while the product gives 1

## Phase 4: User Story 2 - ring past the end (P1)

- [X] T005 [US2] In src/analysis/findings.cpp formCheck, after the start rule: when `first` is null, find the note with the latest end (ties: lower track index, lower id); when its end > `c.timeMap.barToTick(want + 1)`, push form.extra_bars (Hard, Violated, same requested/actual and extras) located at that note, message "a note from bar <s> rings to bar <e>, past the requested <want> bars and the one-bar ring-out"
- [X] T006 [US2] Case `ring` in the same program: brief `{"sections":[{"label":"a","bars":4}]}` (4 bars, findings.cpp:560); a note from bar 4 to bar 7 -> one form.extra_bars at that note; ends inside bar 5 -> none; starts in bar 6 -> today's message; PF-2 stand-in (starts only) gives 0 on the ringing song while the product gives 1

## Phase 5: User Story 3 - import notes (P2)

- [X] T007 [US3] In src/midi/smf.cpp after the byChannel loop of each file track: when `smf.format != 0` and more than one part was made from it, push `{kTrackSplitByChannel, "file track <ti+1> '<name>' plays on channels <list>; it became the parts '<a>', '<b>'", ti, 0}` (smf.cpp includes midigenesis/midi/song_open.h for the code)
- [X] T008 [US3] In src/midi/smf.cpp after `c.timeMap.setTempos(tempos)` and the meters: for each tempo with tick > 0 and `tickToBar(tick).tickInBar != 0`, push `{kTempoInsideBar, "tempo change to <bpm> BPM at bar <b> beat <beat> (tick <t>) is inside a bar; it is kept at its tick", -1, tick}`
- [X] T009 [US3] In src/cli/main.cpp cmdValidate print open notes as `note [<code>] <message>` (warnings unchanged)
- [X] T010 [US3] Cases `split` and `tempo` in the program: format 1 file, track 2 "Keys" on channels 0 and 1 -> one split note naming "Keys ch1" and "Keys ch2"; same file as format 0 -> none; tempo at bar 2 beat 3 -> one tempo note; tempo at tick 0 and at a bar line -> none; isOpenNote is true for both codes; the song read is the same with and without the new lines (FR-006: tracks, notes, tempos compared to a copy read before the report was looked at)
- [X] T011 [US3] `write <dir>` in the program writes overlap.mid, split.mid, tempo.mid, ring.mgproj and brief.json; tests/cli/midi_checks_seen.cmake runs `midigenesis validate` on the three files and `midigenesis adherence ring.mgproj --brief brief.json --findings`, expects the named lines (warning for the overlap, note lines for split and tempo, form.extra_bars in the JSON), and runs PF-3 on its own output
- [X] T012 Register `core.midi_checks_seen` (cases overlap, ring, split, tempo; one test with all) in tests/core/CMakeLists.txt and `cli.midi_checks_seen` in tests/cli/CMakeLists.txt (judged by exit code, no pass pattern)

## Phase 6: Polish

- [X] T013 docs/cli/README.md: add the three new codes where the import and validate codes are listed
- [X] T014 After the combined build: the committed-plan lists of SC-004 (every `tests/fixtures/**/*.mgl`: `mgl compile --out x.mid`, then `validate x.mid`; base programs of fb5dd0b012 and this build) into checks/committed-plans.md. Before: done, raw lists in C:/GIT/MidiGenesis-tmp/committed-plans-4163/ (before-fb5dd0b012.tsv, later-5a4c65af3e.tsv). After: open, waits for a run of run.sh and run.sh --compare from that folder (done: after list measured at 04e0c32c4d and fd41692173, the same bytes; exactly the 4 predicted lines in 3 plans; checks/committed-plans.md section 4, C:/GIT/MidiGenesis-tmp/batch-p-logs/mg4163-committed-plans-fd41692173/)

## Dependencies

T001 → T002 → T003-T004 → T005-T006 → T007-T011 → T012 → T013; T014 after the build.

## Implementation Strategy

US1 and US2 first (P1); about 3 hours; no split.

## Phase 7: Convergence

- [X] T015 Run `core.midi_checks_seen`, `cli.midi_checks_seen` and the rest of the regex in the second shared build, then write checks/committed-plans.md (T014) per SC-001, SC-003, SC-004 (partial: written, not built or run) (done: the 9 tests of the regex passed in the combined build: core.midi_checks_seen at fd41692173 (C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-rerun3-fd41692173.log), the others at 04e0c32c4d (C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-tests-final.log); checks/committed-plans.md written (T014))
- [X] T016 Add a split case for a file track with notes on one channel and only controllers on another (the line names both parts) in tests/core_standalone/midi_checks_seen_check.cpp per Edge Cases (partial: rule met at src/midi/smf.cpp:991, not tested)
- [X] T017 Reader a44: losses first, tempo notes grouped, only the two MG-4163 codes as notes, warnings counted: src/midi/song_open.cpp importLinesForPeople, isImportLoss, isNothingLostNote, importWarningCount; src/cli/main.cpp validate; src/analysis/metrics_batch.cpp `lost:`; src/gui/mainwindow.cpp import message (FR-005, FR-006)
- [X] T018 Case `people` (ritardando with three losses, PF-5, PF-6) in tests/core_standalone/midi_checks_seen_check.cpp; validate and analyze on ritard.mid in tests/cli/midi_checks_seen.cmake; Studio test lossesBeforeTempoNotes (PF-7) in tests/gui/test_import_damaged.cpp, registered as gui.import_losses_before_tempo_notes in tests/qt/CMakeLists.txt (US3 scenarios 4-5, SC-005)
- [X] T019 docs/cli/README.md "Checks you can see": only the two codes are notes, losses keep `warning`, losses first, tempo notes grouped
- [X] T021 Reader a44, second note: one shared writer `writeImportLines` for analyze and lanes export (src/midi/song_open.cpp, src/analysis/metrics_batch.cpp, src/cli/lanes_cli.cpp) with a lanes export check on ritard.mid; overlaps per channel of one port (src/core/validate.cpp) with port cases in the core test; Background without code names
- [X] T020 Run the T018 tests with the regex of T015 plus `gui.import_losses_before_tempo_notes` and `backlog.mg_1604.studio_asks_before_opening_damaged_file` in the second shared build (done: the T015 regex as above, gui.import_losses_before_tempo_notes and backlog.mg_1604.studio_asks_before_opening_damaged_file passed at e16ba99584 (C:/GIT/MidiGenesis-tmp/batch-p-logs/r3-extra-1175.log))

Read on 2026-12-22 at d9cdbc961c, rows FR-005, FR-006, FR-007, SC-004, SC-005 and US3/AC4-5 re-read after reader a44 (written, not built or run):

| Item | Code | Assertion |
|------|------|-----------|
| FR-001 | src/core/validate.cpp:86-116 (per channel of one port, ports at :91-96, ch10 and muted skipped at :93, first other track by index, message :105-109) | tests/core_standalone/midi_checks_seen_check.cpp:84-85 one warning, track B, tick 480, names 'A' and 'B', C4, channel 1; :97/:100/:103 two channels, ch10, muted give none; :124 inside one track only score.overlap; tests/cli/midi_checks_seen.cmake:53 |
| FR-002 | src/core/validate.cpp:105 Severity::Warning; :177 skipped when errorsOnly | tests/core_standalone/midi_checks_seen_check.cpp:91 no error with OverlapPolicy::Reject; :95 none with errorsOnly |
| FR-003 | src/analysis/findings.cpp:396-418 (latest end, ties lower track then id; end > barToTick(want+1); Hard) | tests/core_standalone/midi_checks_seen_check.cpp:159-161 one Hard finding at the ringing note, "rings to bar 7"; :164-165 ends inside bar 5 and at its bar line give none; :167 one tick past gives one; :172 a late start keeps today's text; tests/cli/midi_checks_seen.cmake:73 |
| FR-004 | src/midi/smf.cpp:990-1000 (format != 0, more than one part, names every part) | tests/core_standalone/midi_checks_seen_check.cpp:291-295 one line, track 1, "file track 2 'Keys' plays on channels 1, 2", "'Keys ch1', 'Keys ch2'"; :267 format 0 none; tests/cli/midi_checks_seen.cmake:59-62 note line, no warning line |
| FR-005 | src/midi/smf.cpp:819-826 (tick > 0, off a bar line, one report line each); src/midi/song_open.cpp:86-109 importLinesForPeople (losses first, one grouped tempo line at the first's place); :78 isNothingLostNote; src/cli/main.cpp:954-958 (only the two codes as `note`); src/midi/song_open.cpp:112-119 writeImportLines, called by src/analysis/metrics_batch.cpp:72 and src/cli/lanes_cli.cpp:296; src/gui/mainwindow.cpp:2255-2262 | tests/core_standalone/midi_checks_seen_check.cpp case tempo (one line at tick 2880); casePeople :321-337 (40 lines in the report, losses at 0-2, one tempo line at tick 120 with the grouped text), :354 one note; tests/cli/midi_checks_seen.cmake ritard.mid validate, analyze and lanes export (one tempo line, losses before it); tests/gui/test_import_damaged.cpp lossesBeforeTempoNotes (one "tempo change to") |
| FR-006 | only rep.warnings and diagnostics are added (validate.cpp:105, findings.cpp:415, smf.cpp:825, :997); song_open.cpp:76 isImportLoss, :80-84 importWarningCount; song_open.cpp:114 `lost:`; mainwindow.cpp:2260 `Lost:` | tests/core_standalone/midi_checks_seen_check.cpp:297-298 parts as today; :325 tempo kept at its tick; casePeople :358 count = lines - 40, :359-368 losses labelled warning; tests/cli/midi_checks_seen.cmake `warning [import.*]` x3 and `note [import.tracks_left_out]` x0, `lost:` x3 and `note: the file has` x0; Studio test count and `Lost:` lines |
| FR-007 | PF-1 tests/core_standalone/midi_checks_seen_check.cpp:62-73, PF-2 tests/core_standalone/midi_checks_seen_check.cpp:145-151 | tests/core_standalone/midi_checks_seen_check.cpp:87 per-track memory finds 0, product 1; :162 start-only finds 0, product 1; PF-5 midi_checks_seen_check.cpp:278 (report order), PF-6 :359-368 (isOpenNote as the label), PF-7 tests/gui/test_import_damaged.cpp:235-240 (the message of fb5dd0b012) |
| SC-001 | the four rules above | tests/core_standalone/midi_checks_seen_check.cpp cases overlap, ring, split, tempo and their twins; tests/cli/midi_checks_seen.cmake:53-76 |
| SC-002 | PF-1, PF-2 (and PF-3 in tests/cli/midi_checks_seen.cmake:46-52) | tests/core_standalone/midi_checks_seen_check.cpp:87, :162; tests/cli/midi_checks_seen.cmake expect() on the copy without the line |
| SC-003 | existing rules unchanged: start rule findings.cpp:381-395 first, score.overlap loop untouched | findings_check caseForm (note ending at the end gives no finding), large_song_path oracle compares only duplicate_id and overlap; not run yet (T015) |
| SC-004 | checks/committed-plans.md: the list before (fb5dd0b012, 278 plans) is measured, 4 new lines in 3 plans are predicted | gap: the list after needs the combined build (T014, T015; commands in section 4 of that file), compared per plan as sets of lines |
| SC-005 | as FR-005 and FR-006 | tests/cli/midi_checks_seen.cmake ritard.mid block; tests/gui/test_import_damaged.cpp lossesBeforeTempoNotes; not built or run (T020) |
| US1/AC1-3 | as FR-001, FR-007 | tests/core_standalone/midi_checks_seen_check.cpp:84-87, :95; two ports :106-119 |
| US2/AC1-4 | as FR-003, FR-007 | tests/core_standalone/midi_checks_seen_check.cpp:159-172 |
| US3/AC1-3 | as FR-004, FR-005 | tests/core_standalone/midi_checks_seen_check.cpp:288-334 |
| US3/AC4-5 | as FR-005, FR-006, FR-007 (PF-5 :264, :338-342; PF-6 :345-354; PF-7 test_import_damaged.cpp:235-240) | the three tests of T018 |
