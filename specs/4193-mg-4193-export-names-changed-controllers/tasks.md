# Tasks: MG-4193 MIDI export never changes a value without saying so

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/report-lines.md](contracts/report-lines.md)

**Tests**: requested (FR-006, SC-001..SC-003).

**CTest regex**:
`^(core\.midi_value_limits|cli\.midi_value_limits|core\.smf_.*|core\.r6_export_drop_report|cli\.r6_export_report.*|cli\.midi_export.*|export\.smf_.*|core\.util_midi_export_digest|backlog\.cap_0173\.ac04_drop_report_per_file|backlog\.cap_0177\.ac0[56].*|governance\.r6_test_honesty)$`

**Planted fault**:
- PF-1 (`core.midi_value_limits`): a stand-in writer that cuts each value to seven bits (`v & 0x7F`, today's rule) gives 72
  for volume 200; the test asserts that the product writes 127 and that the stand-in's value differs.
- PF-2 (`cli.midi_value_limits`): each expected line is looked for again in the output with that line taken out, and must
  be missing there.

## Phase 1: Setup

- [X] T001 Copy the two projects of research.md into tests/fixtures/midi_export/value-limits-bad.mgproj and value-limits-good.mgproj (made from tests/fixtures/lanes/pressure-kick-quiet.mgl, GTR controls as in research.md)

## Phase 2: Foundational

- [X] T002 In include/midigenesis/midi/smf.h add `struct SmfValueLimit` (fields as data-model.md: track, trackName, kind, number, noteId, tick, position, value, written), `std::vector<SmfValueLimit> limited;` in SmfExportReport after `tuningGaps` (MG-4195's `muted` goes before it on merge), and `std::vector<std::string> limitLines() const;` ("at most 100 lines per file; when there are more, one more line gives the count of the rest")

## Phase 3: User Story 1 - controllers, program, bend, pressure (P1)

- [X] T003 [US1] In src/midi/smf.cpp compositionToSmf: a `fit` lambda (value, lo, hi, kind, number, noteId, tick) returning the clamped value and recording a SmfValueLimit when it differs and `report` is given; use it in the control switch for program (0..127), controller number and value (0..127), pitch bend (-8192..8191, replacing std::clamp), channel pressure and poly pressure key and value (0..127)
- [X] T004 [US1] In src/midi/smf.cpp define SmfExportReport::limitLines(): "track <ti+1> '<name>': <kind> [<number> ]<value> at tick <t> (<position>) written as <w>" (velocity kinds: "note <id> key <k> <kind> ..."), first 100, then "<n> more values limited"
- [X] T005 [US1] In src/export/package.cpp midiExportReportLines add `midi_value_limited: <line>` after the key lines and `export_drop: value_limited=<n>` between key_change and same_pitch_overlap; midiExportReportText's items adds `r.limited.size()`; makeExportDropReport adds one item per limited value (kind `value_limited`, action `changed`, track, tick, pitch = the note key or -1, detail = the line); src/cli/studio/studio_album_export.cpp:424 pushes limitLines() after describe()
- [X] T006 [US1] tests/core_standalone/midi_value_limits_check.cpp case `controls`: the four planted values give 127, 127, 8191, 127 in the written events, four records with the contract's lines, controller 200 as a number gives 127 and a record; PF-1 stand-in gives 72; events equal with and without a report

## Phase 4: User Story 2 - velocity (P1)

- [X] T007 [US2] In src/midi/smf.cpp note loop: velocity through `fit` (1..127, kind `velocity`, number = key, noteId); release velocity 0 gives 64 without a record, below 0 gives 64 with a record, above 127 gives 127 with a record
- [X] T008 [US2] Case `velocity` in the same program: velocities 200, 0 and -5 give 127, 1, 1 with records; release 300 gives 127 with a record, 0 gives 64 without; cap: 150 values give 100 lines and "50 more values limited"

## Phase 5: User Story 3 - valid songs unchanged (P1)

- [X] T009 [US3] Case `valid` in the program: a song with every kind at both ends of its range writes the same events as the seven-bit stand-in (identity) and gives no record; midiExportReportLines of an empty report stays empty
- [X] T010 [US3] tests/cli/midi_value_limits.cmake (fixtures copied into WORK as bad.mgproj and good.mgproj, commands run in WORK with relative names, as the base run): `midigenesis export bad.mgproj --out bad.mid` prints the four contract lines and `export_drop: value_limited=4` (PF-2 on each); `midigenesis export good.mgproj --out good.mid` prints `sha256=3500eff0a32be7d75180a66b724029e8bb81a60cee1aa3dbfcdf1267abe468c4` and no `midi_value_limited`
- [X] T011 Register `core.midi_value_limits` in tests/core/CMakeLists.txt and `cli.midi_value_limits` in tests/cli/CMakeLists.txt

## Phase 6: Polish

- [X] T012 docs/cli/README.md: the `midi_value_limited` line and `value_limited` drop kind where the export report lines are listed
- [X] T013 After the second shared build: run the regex, log beside the others

## Dependencies

T001 → T002 → T003-T006 → T007-T008 → T009-T011 → T012; T013 after the build.

## Phase 7: Convergence

- [X] T014 Add a `lanes export bad.mgproj --layout general-14` check to tests/cli/midi_value_limits.cmake: the four `midi_value_limited:` values and `export_drop: value_limited=4` on the error output per FR-003 (partial: the lane export prints through printMidiExportReport at src/cli/lanes_cli.cpp:388 and :457, untested)
- [X] T015 src/export/production_midi.cpp songFileReport keeps the limited values of the written tracks, numbered as written, when muted tracks are left out (found while doing T014; core case `production`, PF-3) per FR-003 (partial)
- [X] T016 Note keys and the track's own program through `fit` in src/midi/smf.cpp compositionToSmf (keys before the same-key check, on and off alike; limitLines without "key" for the key kind); core case `keys` with PF-1 per FR-001 and Edge Cases (missing: keys were cut to seven bits; every way read checks the range first, so this is the last guard, Edge Cases)

Read on 2026-12-22 at 65d53e3078, rows FR-001 and Edge cases re-read after T016 (written, not built or run; T013 runs it):

| Item | Code | Assertion |
|------|------|-----------|
| FR-001 | src/midi/smf.cpp:625-644 fit/byte (clamp, record when changed); track program :661, keys :689 (before the same-key check); program change :666, controller number and value :668-670, bend :673, channel pressure :677, poly key and value :679-680, velocity :694, release :696-699 (0 -> 64 without a record, < 0 -> 64 recorded, > 127 -> 127) | tests/core_standalone/midi_value_limits_check.cpp:78-87 (127, 127, 8191, 127), :109-112 (controller number, poly pressure), :136-145 (velocities 127, 1, 1; release 127 and 64, release 0 not recorded), :197-218 caseKeys (keys 127 and 0 on and off, track program 127, PF-1 gives 2) |
| FR-002 | src/midi/smf.cpp:487-500 limitLines (track, name, kind, number or note and key, tick, position, value, written) | tests/core_standalone/midi_value_limits_check.cpp:89-92, :140-143; tests/cli/midi_value_limits.cmake:54-57 (the four contract lines) |
| FR-003 | src/export/package.cpp:1263, :1267 (lines and drop count, also in the MCP JSON through midiExportReportJson :1271-1279), :1281-1286 item count, :1312 drop items; src/cli/studio/studio_album_export.cpp:301 (drop report), :425 (album notes); every CLI MIDI export through printMidiExportReport | tests/core_standalone/midi_value_limits_check.cpp:93-100 (text, count, drop items); tests/cli/midi_value_limits.cmake:53-59; lane export :63-72 (T014); song file without muted tracks src/export/production_midi.cpp songFileReport, tests/core_standalone/midi_value_limits_check.cpp caseProduction (T015) |
| FR-004 | clamp is the identity in range (smf.cpp:626), as `& 0x7F` was | tests/core_standalone/midi_value_limits_check.cpp:178-189 (no record, same events, ends of every range); tests/cli/midi_value_limits.cmake:65-71 (good.mid SHA-256 of fb5dd0b012) |
| FR-005 | src/midi/smf.cpp:488, :499 (100 lines, then "N more values limited") | tests/core_standalone/midi_value_limits_check.cpp:147-152 |
| FR-006 | PF-1 tests/core_standalone/midi_value_limits_check.cpp:65-66 (seven-bit cut) | :79 PF-1 gives 72, the writer 127; PF-2 tests/cli/midi_value_limits.cmake:26-37 |
| SC-001 | as FR-001, FR-002 | tests/cli/midi_value_limits.cmake:52-61; not run (T013) |
| SC-002 | as FR-004 | tests/cli/midi_value_limits.cmake:64-71; not run (T013) |
| SC-003 | existing export tests | gap until T013 (regex of tasks.md) |
| US1/AC1-3 | as FR-001, FR-006 | tests/core_standalone/midi_value_limits_check.cpp:68-115 |
| US2/AC1-3 | as FR-001 (velocity) | tests/core_standalone/midi_value_limits_check.cpp:117-155 |
| US3/AC1 | as FR-004 | tests/cli/midi_value_limits.cmake:64-71; tests/core_standalone/midi_value_limits_check.cpp:157-189 |
| Edge cases | cap :147-152; controller number and poly pressure :105-112; exit code: export() fails on a non-zero exit (midi_value_limits.cmake:40-44); bytes change only where limited: core :102 (same events with and without a report) | — |

Note keys (former open point): limited and named since T016 as the writer's last guard; Edge Cases list the ways in that check the range first and those not read.

## Phase 8: Convergence

Written on 2026-12-23 after an independent reader's finding (two commands limited values without a line); not compiled, so
every box stays open until the build has run.

- [X] T017 Print the export report in `midigenesis pipeline --out` and `midigenesis preview --out` (src/cli/main.cpp cmdPipeline, cmdPreview; docs/guides/professional.md names both) per FR-007 (partial: written)
- [X] T018 Checks for both commands in tests/cli/midi_value_limits.cmake (the planted project and its valid twin through the pipeline, D dorian through the preview) per SC-004 (partial: written)
- [X] T019 Build, run the regex above, then apply C:/GIT/MidiGenesis-tmp/spec-handover/planted-4193-pipeline-preview-silent.patch and see cli.midi_value_limits fail per SC-004 (missing)
- [X] T020 Decide about the writers that still drop the report: `additive-compare --out` (src/cli/main.cpp:3346), `recipes compose --out` (src/cli/recipes_cli.cpp:215), `seam-preview --out` (src/cli/seam_preview_cli.cpp:47) and the studio's generator browser (src/gui/generator_browser.cpp:666); a lead decision, per FR-007 (partial)

Read on 2026-12-23 at 3d47ecf680 (not built or run; the rows above keep the line numbers of their own reading):

| Item | Code | Assertion |
|------|------|-----------|
| FR-007 pipeline | src/cli/main.cpp:3552-3556 | tests/cli/midi_value_limits.cmake:74-96 [planted-4193-pipeline-preview-silent.patch] |
| FR-007 preview | src/cli/main.cpp:3491-3495 | tests/cli/midi_value_limits.cmake:98-108 [same patch]; a limited value itself cannot be produced by a preview command, so the approximated key stands for the report |
| SC-004 | as FR-007 | tests/cli/midi_value_limits.cmake:74-108; not run (T019) |

## Phase 9: Convergence

The lead's answer to T020 on 2026-12-23: the four places named there print the report. Boxes are ticked from logs only.

- [X] T021 Print the report for every file of `additive-compare --out`, `recipes compose --out` and `seam-preview --out`, and in the message of the studio's generator browser, with the shared function, per FR-007 (partial: written)
- [X] T022 The list of every place that writes MIDI, tests/cli/midi_writers.tsv, and its test `cli.midi_writers_report` with three planted faults in every run, per FR-008 and SC-005 (partial: written)
- [X] T023 Checks for the recipe, the eight seam files (tests/cli/midi_value_limits.cmake) and the generator browser (tests/gui/test_generator_browser.cpp) per SC-004 (partial: written)
- [X] T024 Build, run the tests of quickstart.md, then apply planted-4193-more-writers-silent.patch and see `cli.midi_value_limits`, `cli.midi_writers_report` and `test_generator_browser` fail per SC-004 (missing)
- [X] T025 (Closed: carried by MG-4327 (lead decision 2026-12-23); the 14 places stand in tests/cli/midi_writers.tsv.) Decide about the 14 places the list names as silent (among them `studio song create --out`, `studio snapshot --out`, `studio album transition`, the candidate export and the dragged part clip of the studio, campaigns, archives); a lead decision, outside this feature, per FR-008 (partial)

| Item | Code | Assertion |
|------|------|-----------|
| FR-007 additive-compare | src/cli/main.cpp cmdAdditiveCompare | cli.midi_writers_report (no value or key of it can be changed, so no line can be produced) |
| FR-007 recipes compose | src/cli/recipes_cli.cpp, after "wrote" | tests/cli/midi_value_limits.cmake, recipe in A dorian [planted-4193-more-writers-silent.patch] |
| FR-007 seam-preview | src/cli/seam_preview_cli.cpp `writeMidi` | tests/cli/midi_value_limits.cmake, eight files in D dorian [same patch] |
| FR-007 generator browser | src/gui/generator_browser.cpp `exportPreview` | tests/gui/test_generator_browser.cpp lockedTargetRefusedAndExport, D dorian [same patch] |
| FR-008, SC-005 | tests/cli/midi_writers.tsv (49 files) | tests/cli/midi_writers_report.cmake, planted new file, new call and missing report in every run |

## Run, 2026-12-23

Trial branch trial/reader-fixes-1 at 4b33fa6408 (main 496b67fb6a with this feature, two more reader fixes and
fix/midi-faults-reader), Windows Release. Logs in C:/GIT/MidiGenesis-tmp/trial-reader-fixes-1, patches in
C:/GIT/MidiGenesis-tmp/spec-handover. All 102 tests of the joint regex pass (test3.log), run again after the last planted
fault was taken back. The product guards and the full suite are the gate's.

| Task | Evidence |
|---|---|
| T013, SC-001 to SC-003 | the 29 tests of the regex at the top: passed |
| T017, T018 | `cli.midi_value_limits`: passed |
| T019 | planted-4193-pipeline-preview-silent.patch: `cli.midi_value_limits` red ("pipe-bad.mid: expected 1 x ... got 0") and `cli.midi_writers_report` red |
| T020 | the lead's answer of 2026-12-23: all four places print the report |
| T021, T022, T023 | `cli.midi_value_limits`, `cli.midi_writers_report`, `test_generator_browser`: passed; the recipe tests (`cli.recipes_`) too |
| T024 | planted-4193-more-writers-silent.patch: `cli.midi_value_limits`, `cli.midi_writers_report` and `test_generator_browser` red. `cli.midi_value_limits` stops at its first failure (the recipe), so the silence of `additive-compare` and `seam-preview` is shown by `cli.midi_writers_report`, which names all four files |

Found by the first run, and fixed: the report of `recipes compose` stood between "wrote" and "manifest" and broke the stated
output of the recipe tests; it now follows them (src/cli/recipes_cli.cpp). T025, the 14 silent places: carried by MG-4327 (lead decision 2026-12-23).
