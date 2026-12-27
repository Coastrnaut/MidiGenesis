# Tasks: Studio rewrite lines and written-file read-back (MG-1534)

**Input**: Design documents from `specs/1534-mg-1534-exported-midi-or-package-musician-present-part-2-of-2/`
**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/written-tracks.md, quickstart.md

**Feature CTest regex**: `^backlog\.cap_0179\.` (split a: `^backlog\.cap_0179\.(ac03_report_reads_back_written_file|ac02_studio_rewrites_equal_cli\.lines)$`;
split b adds `^backlog\.cap_0179\.ac02_studio_rewrites_equal_cli$`). Touched-area runs: `^backlog\.cap_017[58]\.`, `^cli\.`
(export-planned, midi-export), and for split b the studio suite.

**Planted faults**:
- `export-readback-program-zero` (test-only `BundleOptions::readbackFault`): program-change data becomes 0 in the written
  bytes; `ac03` must list program 0, proving the report reads the file, not the song.
- Formatter drift (in the test, not product): the `rewrites` mode drops the last rewrite line of the shared formatter's
  output; the `.lines` comparison must fail on it (negative control inside the test).
- Studio drift (split b): the GUI test hides the last line of `lastExportPlanReport_`; the comparison must fail.

## Format: `[ID] [P?] [Story] Description`

## Phase 1: Setup

- [ ] T001 Plant the test song (track 1 two overlapping notes of key 60 on program 33, track 2 program 0, track 3 drums, a mode key, a tempo change at bar 5) as a builder in tests/export/export_owner_check.cpp

## Phase 2: Foundational

- [ ] T002 Add `plannedFileRewriteLines(const PlannedFile&)` and `plannedExportRewriteLines(const PlannedExport&)` (concatenation of `midiExportReportText(<filename>, f.midiReport)` in file order) to include/midigenesis/export/export_planned.h and src/export/export_planned.cpp
- [ ] T003 [P] Add `productionRewriteLines(const ProductionResult&)` (= `midiExportReportText(files.front(), midiReport)`) to include/midigenesis/export/production_midi.h and src/export/production_midi.cpp

## Phase 3: User Story 1 - The studio tells me the same rewrites as the command line (P1)

**Goal**: one formatter for CLI and studio. **Independent test**: CLI stderr equals the formatter's lines.

- [ ] T004 [US1] Use `plannedFileRewriteLines` in `cmdExportPlanned` (src/cli/main.cpp ~1340) and `productionRewriteLines` in `cmdMidiExport` (~3115); stderr stays byte-identical
- [ ] T005 [US1] Add mode `rewrites <song> <out>` to tests/export/export_owner_check.cpp that prints the formatter's lines for export-planned and production MIDI, with the formatter-drift negative control
- [ ] T006 [US1] Add tests/export/export_owner_rewrites.cmake (first line `cmake_minimum_required(VERSION 3.25)`) running `midigenesis export-planned` and `midi-export` on the planted song, comparing stderr with mode `rewrites`, and register `backlog.cap_0179.ac02_studio_rewrites_equal_cli.lines` in tests/export/export_owner.cmake (PASS_REGULAR_EXPRESSION `export_owner_rewrites: OK`)
- [ ] T007 [US1] Split MG-1534b (studio window slot): append `plannedExportRewriteLines` to `lastExportPlanReport_` in `MainWindow::exportPlannedMidiTo` and add `; N rewrite line(s)` only when N > 0, in src/gui/mainwindow.cpp
- [ ] T008 [US1] Split MG-1534b (studio window slot): set the production export's tool tip to `productionRewriteLines` in src/gui/mainwindow.cpp (empty: unchanged message)
- [ ] T009 [US1] Split MG-1534b (studio window slot): GUI test `backlog.cap_0179.ac02_studio_rewrites_equal_cli` in tests/gui/test_studio.cpp (offscreen, timeout) comparing the studio lines with the CLI's stderr, with the studio-drift control

## Phase 4: User Story 2 - The export report reads the written file (P1)

**Goal**: `writtenTracks` in export_report.json from the written bytes. **Independent test**: planted fault shows in the report.

- [ ] T010 [US2] Add `writtenTracksJson(files)` to include/midigenesis/export/package.h and src/export/package.cpp per data-model.md: "firstTempoBpm: null when none", "channel: 1-based of the first channel event, or null", "firstProgram (or null)", "notes: note-on events with velocity > 0", `readbackError` = "<code>: <message>" when `midi::readSmf` fails
- [ ] T011 [US2] Add `Json writtenTracks` to `ExportDropReport`, written by `toJson()` as `"writtenTracks"` after `"fidelity"` only when non-null (src/export/package.cpp:1061)
- [ ] T012 [US2] Fill it in the bundle writer from `fullBytes` (`full_composition.mid`) and `trackBytes` (`tracks/<file>.mid`) next to the MG-2614 fidelity line (src/export/package.cpp ~1497)
- [ ] T013 [US2] Add test-only `readbackFault` to `BundleOptions` (include/midigenesis/export/package.h, next to `failAfterFile` at line 169); `export-readback-program-zero` zeroes program-change data in the bytes written and read back; no CLI flag
- [ ] T014 [US2] Add mode `readback <dir>` to tests/export/export_owner_check.cpp: export the planted song, check every written MIDI file and track is listed with programs 33/0/null and tempo; repeat with the planted fault and require programs 0; and register `backlog.cap_0179.ac03_report_reads_back_written_file` in tests/export/export_owner.cmake

## Phase 5: Polish

- [ ] T015 Check MIDI bytes: the mode `readback` also requires `full_composition.mid` (fault unset, default options: no AI mark, licence, song marks or muted tracks) to equal `midi::writeSmf(midi::compositionToSmf(song))` byte for byte (src/export/package.cpp:1397); no MIDI golden changes expected (name any that does)
- [ ] T016 [P] Document `writtenTracks` in docs/guides/professional.md where export_report.json is described
- [ ] T017 Run the feature regex and touched-area tests through the test token; add rows for new tests to tests/governance/gate_core_step/core-step-dropped-tests.tsv if the core filter drops them; run `^governance\.(interface_index|r6_test_honesty)$`

## Dependencies

- T001 before T005, T006, T014. T002 before T004, T007. T003 before T004, T008. T010 before T011, T012; T013 before T014.
- US1 and US2 are independent; split MG-1534b (T007-T009) waits on T002-T003 only.

## Parallel examples

- T002 and T003 (different files). T010 with T005 (different files).

## Implementation strategy

MVP: split a (T001-T006, T010-T017). Then split MG-1534b in the studio window slot.
