# Tasks: MIDI fidelity: markers, key changes and one export report for every MIDI path (MG-830, R6-254)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/export-report.md, quickstart.md
**Tests**: required (preamble S5, test-first). Named tests: `core.r6_smf_import_markers`, `core.r6_smf_import_key_changes`, `cli.r6_export_report_every_path`, `unit.r6_mcp_export_report`.

## Phase 1: Setup

- [X] T001 Create `tests/r6/midi_fidelity/` and the fixtures `tests/fixtures/r6/midi_fidelity/overlap_lydian.mgl` (A lydian, PAD pad_evolving_sparse, seed 1: one rewrite, one key approximation), `clean_major.mgl` (C major, no overlap) and `album.json` (one track, mg.album/1)

## Phase 2: Foundational (shared report helper, blocks US3)

- [X] T002 Add `midiExportReportLines`, `midiExportReportJson`, `printMidiExportReport` to `include/midigenesis/export/package.h` and `src/export/package.cpp`, reusing `SmfExportReport::describe()` and the bundle's `keyApproxDetail` text (contracts/export-report.md); the bundle output stays unchanged

## Phase 3: User Story 1 - Sections survive a MIDI round trip (P1)

**Independent test**: `core.r6_smf_import_markers`

- [X] T003 [US1] Write `tests/r6/midi_fidelity/smf_import_markers_check.cpp` (composed song with >= 4 sections: export V3 -> import -> labels/startBar/bars equal, no marker warning; hand-built SMF: off-bar marker -> next bar + `import.marker_misaligned`; empty marker, other text on a used bar, marker at/after end -> `import.marker_unused` each + droppedMeta; same text on two tracks merged silently; no marker -> no sections; SMF export version 3 bytes of the composed song are identical with and without an export report) and register `core.r6_smf_import_markers` in `tests/core/CMakeLists.txt`; build and see it fail before T004
- [X] T004 [US1] Implement marker collection and sections in `smfToComposition` in `src/midi/smf.cpp` (plan §A: song end bar, next-bar rule, type = label without trailing digits, energy/tension defaults); T003 passes

## Phase 4: User Story 2 - Key changes and keys on any track are kept (P1)

**Independent test**: `core.r6_smf_import_key_changes`

- [X] T005 [US2] Write `tests/r6/midi_fidelity/smf_import_key_changes_check.cpp` (C major at 0 + D major at bar 5 -> key change bar 4 (0-based); Eb minor on track 2 only -> song key Eb minor, declared; G major track 0 vs A major track 2 at tick 0 -> G kept + `import.key_conflict`; off-bar key -> next bar + `import.key_misaligned`; |sf| > 7 -> `import.key_unsupported`; no key -> default, not declared, no change; D major song with E dorian change at bar 9 exported V3 -> E dorian at bar 9; mg:key text without signature, or disagreeing with the signature on its track and tick -> `import.key_text_ignored`; same-bar collision -> later tick kept + `import.key_conflict`) and register `core.r6_smf_import_key_changes` in `tests/core/CMakeLists.txt`; see it fail before T006
- [X] T006 [US2] Implement key collection from every track, mg:key resolution per (track, tick), conflict, misaligned and malformed rules in `src/midi/smf.cpp` (plan §B); T005 passes

## Phase 5: User Story 3 - Every MIDI export says what it changed (P1)

**Independent tests**: `cli.r6_export_report_every_path`, `unit.r6_mcp_export_report`

- [X] T007 [P] [US3] Write `tests/r6/midi_fidelity/mcp_export_report_check.cpp` (export.midi on the overlap fixture plan and the clean plan as MGL projects of the session root (sessions list `.mgl` only), song.export of a proposed + approved candidate of the compiled fixture, the hand-made RP-178 overlap score (60 at 0-480 and 240-720, D dorian) and a clean score; `export_report` equals `midiExportReportJson`; rewrites 1, key_approximations 1; clean C major score -> empty lines, zero counts; outputs valid against the declared output schemas) and register `unit.r6_mcp_export_report` in `tests/mcp/CMakeLists.txt`; see it fail before T012
- [X] T008 [P] [US3] Write `tests/cmake/r6_export_report_every_path.cmake` and register `cli.r6_export_report_every_path` in `tests/cli/CMakeLists.txt` (mgl compile --project, midi-export, ws import + ws export (text and --json), album set/add-track/export, generate progressive_trance seed 104 key A:lydian --project vs midi-export of it; equal non-empty lines; clean plan prints no report line; refused export (target exists) prints none and keeps exit code; the clean plan's .mid written by `mgl compile` and by `ws export` are byte-identical and equal the SMF export version 3 sha256 pinned from main fed79d96 (SC-004, FR-013)); see it fail before T009-T011
- [X] T009 [US3] Report in `midigenesis generate --out` and `midigenesis mgl compile --out` (`src/cli/main.cpp`, `src/cli/mgl_cli.cpp`) on stderr after the write
- [X] T010 [US3] `midiReport` in `exporter::ProductionSmf`/`ProductionResult` (`include/midigenesis/export/production_midi.h`, `src/export/production_midi.cpp`) and print it in `cmdMidiExport` (`src/cli/main.cpp`)
- [X] T011 [US3] Report in `midigenesis_ws export` (mid; stderr + `--json` `export_report`) and `album export` (one block per .mid; `ExportFile::midiReport` in `include/midigenesis/composer/album.h`, `src/composer/album.cpp`) in `src/cli_ws/ws_cli.cpp`
- [X] T012 [US3] `export_report` result field and required output-schema property in `export.midi` (`src/mcp/export_tools.cpp`) and `song.export` (`src/mcp/song_workspace_tools.cpp`); T007 and T008 pass
- [X] T013 [US3] Re-pin the MCP catalogue (`python -I scripts/update_goldens.py --class mcp --reason "MG-830: export_report field in export.midi and song.export"` on a clean, freshly built tree; commit with trailer `Re-pin-cause: MG-830`) and regenerate `docs/mcp/tool-catalog.md` if `mcp.tool_catalog_current` requires it

## Phase 6: Polish and verification

- [X] T014 Update `docs/guides/daw-compatibility.md` and `docs/guides/workspace-cli.md` (report lines on every MIDI path; markers and key changes kept on import)
- [X] T015 Test-count check: `ctest --preset windows-msvc-release -N -R "^(core\.r6_smf_import_markers|core\.r6_smf_import_key_changes|cli\.r6_export_report_every_path|unit\.r6_mcp_export_report)"` gives `Total Tests: 4`
- [X] T016 Run the four named tests in windows-msvc-release (below-normal, -j 8); core-release build and tests: skipped in the slot (B6, the gate covers them)
- [ ] T017 Merge main (committed at once), Release build, full Release ctest `-j 8`; rerun load-related timeouts alone and record both counts
- [ ] T018 Write `.autonomy/evidence/MG-830/midi-fidelity.md` (commands, exit codes, log sha256, revision); checklist count 0 (`grep -c "\- \[ \]" checklists/*.md`); P9 report

## Dependencies

- T001 -> all; T002 -> T009..T012; T003 -> T004; T005 -> T006 (T004 and T006 both edit `src/midi/smf.cpp`: sequential); T007, T008 -> T009..T012 -> T013; T013..T014 -> T015..T018.
- US1, US2, US3 are independent apart from the shared file `src/midi/smf.cpp` (US1, US2).

## Parallel examples

- T007 and T008 (different files) after T002.
- T003 and T005 test files can be written together; their implementations are sequential (same source file).

## Implementation strategy

MVP = US1 (markers) as the most visible loss; then US2 (keys) in the same file; then US3 (report on all paths) with its schema re-pin last, so the catalogue is pinned once.
