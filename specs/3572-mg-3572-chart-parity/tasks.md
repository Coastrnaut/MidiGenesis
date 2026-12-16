# Tasks: Canonical MIDI and the MG Chart parity tool (MG-3572)

**Input**: specs/3572-mg-3572-chart-parity/ (spec, plan, research, data-model, contracts)
**Tests**: requested (written and compiled, not run: BUILD-1000)

## Phase 1: Setup

- [X] T001 Declare CanonListing, decodeCanonical, compareCanonical and kCanonRules "mid-canon/1" in include/midigenesis/midi/smf_canon.h
- [X] T002 [P] Declare ManifestRow, ParityRow, ParityRun, readManifest, runParity and tableText in include/midigenesis/mgl/chart_parity.h

## Phase 2: Foundational

- [X] T003 Implement the independent decoder (format 0/1, running status, loudness-0 note-on as off, closed leave-out list of research R2, first track name at tick 0) in src/midi/smf_canon.cpp
- [X] T004 Implement compareCanonical (header, then track by track, line by line; first difference "track T event E tick K: <rebuilt> | <delivered>" or "missing") in src/midi/smf_canon.cpp

## Phase 3: User Story 1 - Compare a rebuilt song with its delivered file (P1)

**Independent test**: identical bytes match; re-encoding keeps the hash; one loudness change gives a first difference with track, event and tick.

- [X] T005 [US1] Write tests: fixture rebuild hashes equal to themselves re-decoded, running-status and loudness-0 re-encoding of a fixture keeps the canonical hash, a changed loudness byte gives the expected first difference, a non-MIDI buffer is not ok, in tests/mgl/chart_parity_check.cpp

## Phase 4: User Story 2 - Run the parity of a corpus from a manifest (P1)

**Independent test**: a two-row manifest over the fixtures (delivered files written from the rebuild into a temporary folder) gives two matched rows; a missing file and a bad source give the named causes.

- [X] T006 [US2] Implement readManifest (header with id, dialect, raw_reply, effective_source, delivered_midi, optional build_date; "#" lines skipped; relative paths against the manifest folder; column count, missing column and dialect "industrial" | "funk" refused with line number) in src/mgl/chart_parity.cpp
- [X] T007 [US2] Implement runParity (per row: SHA-256 of the three files, compileChart of the effective source with the row's build date, decode both, causes canonical_differs | build_stopped:<code> | missing_file:<column> | delivered_unreadable | rebuilt_empty, rows in manifest order, totals) and tableText (contract header; tabs and newlines escaped) in src/mgl/chart_parity.cpp
- [X] T008 [US2] Implement addChartCommands with "chart parity" (manifest word, --out required, --overwrite, holdout guard on every path, exit 3/4/7, result schema mg.chart.parity/1, catalog entry) in src/cli/studio/studio_chart.cpp
- [X] T009 [US2] Extend tests: manifest of two fixture rows matches; missing delivered file gives missing_file:delivered_midi; an unbuildable source gives build_stopped:chart.expand.unknown_drum_pitch; malformed manifest is refused with its line, in tests/mgl/chart_parity_check.cpp

## Phase 5: Polish

- [X] T010 Register core.chart_parity (mg_core_tests chart_parity_check, fixture folder argument, PASS_REGULAR_EXPRESSION "chart_parity_check: OK") in tests/mgl/CMakeLists.txt
- [X] T011 Re-configure the slot and compile mg_core_midi, mg_core_mgl, chart_parity_check and mg_studio_cli through cmake/build_token.cmake (check QUIET first)
- [X] T012 Record for the lead the shared-registry change: `void addChartCommands(Registry& r);` in src/cli/studio/studio_core.h and `addChartCommands(r);` in src/cli/studio/studio_commands.cpp, plus the studio option mapping for --out/--overwrite in specs/3572-mg-3572-chart-parity/tasks.md notes

## Dependencies

T001-T002 → T003-T004 → T005 (US1) → T006-T009 (US2) → T010-T012. US2 needs US1's decoder.

## Parallel examples

T001 and T002 touch different headers. T008 can be written while T006-T007 are compiled.

## Implementation strategy

MVP is US1 (decoder and comparison); US2 adds the manifest run that MG-3574 uses.

## Implementation notes (2026-12-14)

- Compiled: mg_midi, mg_core_mgl, chart_parity_check, mg_studio_cli (build/c3572-b1.log, exit 0). core.chart_parity written and compiled, not run (BUILD-1000).
- Shared-registry change for the integration lane (T012): add `void addChartCommands(Registry& r);  // MG-3572: chart parity (studio_chart.cpp)` to src/cli/studio/studio_core.h beside addCorpusCommands, and `addChartCommands(r);  // MG-3572` in src/cli/studio/studio_commands.cpp after `addCorpusCommands(r);`. Options used: positional manifest (params.args), --out and --overwrite, which the studio parser already maps for every command. The local declaration in studio_chart.cpp can stay or be removed then.
- The corpus run (industrial 035, funk 002, then 400) is MG-3574's and waits for the factory stop and the window reset (brief rule).

## Phase R: Second-reader fixes (2026-12-14)

- [X] T101 M1: an empty manifest is never a match: parityAllMatched (rows > 0 and all matched) in include/midigenesis/mgl/chart_parity.h, used by `chart parity` in src/cli/studio/studio_chart.cpp; core.chart_parity checks it
