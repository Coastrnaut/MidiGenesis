# Tasks: Every export names the muted parts it writes (MG-4292)

**Input**: specs/4292-mg-4292-muted-part-named-everywhere/ (spec.md, plan.md, research.md, data-model.md,
contracts/muted-parts.md, quickstart.md)

**Tests**: requested (acceptance needs a test on the person's way with a planted fault "silent"). Each red test is
committed before its fix. Every box stays open until the integration builder's log shows the code built and the test
run (resume-2100.md).

**Test names**: `test_mg4292_muted_part_window` (Qt offscreen), `core.mg4292.muted_part_studio` (in process),
`mcp.mg4292.muted_part` (Qt-free), `cli.mg4292.muted_part` (CMake driver).

## Phase 1: Setup (the shared words)

- [ ] T001 Add the `where` argument to `mutedPartLines(const Composition& song, bool leftOut, bool optionHint = true, std::string_view where = "the MIDI files")` in include/midigenesis/export/package.h and src/export/package.cpp; "is in <where> with ..." and "is left out of <where> (...)"; MG-4195 callers unchanged (their words stay byte for byte, tests core.mg4195.muted_part and cli.mg4195.muted_part)

## Phase 2: Foundational

- [ ] T002 Add `std::vector<std::string> mutedParts` to `CandidateExportResult` in include/midigenesis/orchestration/candidate_export.h (in memory only, never in the manifest)

## Phase 3: User Story 1 - The studio window (Priority: P1)

**Goal**: bundle, production MIDI, planned MIDI and the candidate panel name each muted part where the result is shown.

**Independent Test**: `test_mg4292_muted_part_window`.

- [ ] T003 [US1] Red test tests/gui/test_mg4292_muted_part_window.cpp: a song with Lead (2 notes), Pad (muted, 1 note); exportBundleTo, exportProductionMidiTo and exportPlannedMidiTo each give a status bar message that ends with "; track 2 'Pad' is muted in the song but is in the MIDI files with its 1 note, so it plays there"; exportBundleTo with `bo.excludeMuted` gives "... and is left out of the MIDI files (1 note)"; the same song unmuted gives no "is muted in the song"; the written .mid of each export equals the one of the same song unmuted (bytes equal; the mute flag is not written into MIDI, MG-4195 SC-002); a 32-lane song (the planned export test's lanes32) with lane 3 muted, exported with the split, names lane 3 once; the candidate panel (set up as tests/gui/test_candidate_decisions_panel.cpp, a stored candidate whose score has Pad muted) shows the line in its result text
- [ ] T004 [US1] Fix src/gui/mainwindow.cpp: append `"; " + line` for each `exporter::mutedPartLines(comp, leftOut, false)` to the status bar message of exportBundleTo (leftOut = bo.excludeMuted), exportProductionMidiTo (leftOut = opt.excludeMuted) and exportPlannedMidiTo (leftOut = false)
- [ ] T005 [US1] Fix src/orchestration/candidates/candidate_export.cpp (fill `mutedParts` from the exported version's score, leftOut false, no hint) and src/gui/candidate_decisions_panel.cpp (one line each in the result text after the file list)
- [X] T006 [US1] Planted fault patch C:/GIT/MidiGenesis-tmp/spec-handover/planted-4292-window-silent.patch (reverse of T004/T005), checked with `git apply --check` (reader PL, 2026-12-24: plant log spec-handover/MG-4292-plants-run-2026-12-24/planted-4292-window-silent-2026-12-24.log: the runner's copy applied to mainwindow.cpp, candidate_export.cpp, candidate_decisions_panel.cpp and export_assistant_dialog.cpp, test_mg4292_muted_part_window fails; baseline-ee3613dc.log 5 of 5 passed)

## Phase 4: User Story 2 - The studio and workspace commands (Priority: P2)

**Goal**: `studio export`, `studio snapshot --out`, `studio album export` and `midigenesis_ws export` name each muted part.

**Independent Test**: `core.mg4292.muted_part_studio`, `cli.mg4292.muted_part` (ws part).

- [ ] T007 [US2] Red test tests/cli/studio/mg4292/mg4292_muted_part_studio_check.cpp with registration in tests/core/CMakeLists.txt (`core.mg4292.muted_part_studio`, links mg_studio_cli mg_core, PASS "mg4292_muted_part_studio_check: OK"): `studio export --format mid|package|production` gives `result.muted_parts` == ["track 2 'Pad' ... so it plays there (--exclude-muted leaves it out)"], with `--exclude-muted` the left-out line; `--format musicxml` the "score" line; `--dry-run` the same field; `studio snapshot --out x.mid` the line without the hint; `studio album export` "<id>: track 2 'Pad' ..."; an unmuted version gives no `muted_parts` field; song.mid bytes equal compositionToSmf of the version; the album manifest and every studio manifest hold no "is muted in the song"
- [ ] T008 [US2] Red test tests/cmake/mg4292_muted_part_cli.cmake (ws part) with registration in tests/generators/CMakeLists.txt (`cli.mg4292.muted_part`, -DCLI, -DWS) and a reason in tests/r6/end_user_paths/honesty-reasons.json: `midigenesis_ws import muted.mgproj --into ws` then `export ws --out ws.mid` prints "muted_part: track 2 'Pad' ... so it plays there" before "exported version"; `--json` has `muted_parts`; the unmuted song prints none; ws.mid equals the unmuted song's ws.mid
- [ ] T009 [US2] Fix src/cli/studio/studio_album_export.cpp cmdExport: `muted_parts` from `mutedPartLines(whole, excludeMuted, true, fmt == "musicxml" ? "the score" : "the MIDI files")` for mid, musicxml, package and production, set only when not empty (also on a dry run)
- [ ] T010 [US2] Fix src/cli/studio/studio_album_export.cpp cmdAlbumExport: `muted_parts` with "<album track id>: <line>" for each input score (no hint), top level of the reply only, never in `album` or the manifest
- [ ] T011 [US2] Fix src/cli/studio/studio_commands.cpp cmdSnapshot: `muted_parts` for format mid (no hint)
- [ ] T012 [US2] Fix src/cli_ws/ws_cli.cpp export: for format mid, `muted_part: <line>` on c.out before the "exported version" line, and `muted_parts` in the --json object (no hint)
- [X] T013 [US2] Planted fault patch C:/GIT/MidiGenesis-tmp/spec-handover/planted-4292-commands-silent.patch (reverse of T009-T012), `git apply --check` (reader PL, 2026-12-24: plant log spec-handover/MG-4292-plants-run-2026-12-24/planted-4292-commands-silent-2026-12-24.log: the runner's copy applied to studio_album_export.cpp, studio_commands.cpp and ws_cli.cpp, core.mg4292.muted_part_studio and cli.mg4292.muted_part fail; baseline-ee3613dc.log 5 of 5 passed)

## Phase 5: User Story 3 - MCP (Priority: P3)

**Goal**: `export.midi`, `export.musicxml` and `song.export` replies have `muted_parts`; every other field unchanged.

**Independent Test**: `mcp.mg4292.muted_part`.

- [ ] T014 [US3] Red test tests/core_standalone/mg4292_muted_part_mcp_check.cpp with registration in tests/mcp/CMakeLists.txt (`mcp.mg4292.muted_part`, links mg_mcp, PASS "mg4292_muted_part_mcp_check: OK"): McpWorkspaceFixture with a song whose Pad is muted: `export.midi` has `muted_parts` == the MIDI line and the same `sha256` and `base64` as the reply for the same song unmuted; `export.musicxml` the "score" line; the unmuted song has no field; `song.export` (harness of mcp_authoring_check.cpp, locked muted LEAD, approval simulated through the service) has `muted_parts`
- [ ] T015 [US3] Fix src/mcp/tools/export_tools.cpp exportMidi and exportMusicXml (where "the score"), src/mcp/tools/song_workspace_tools.cpp exportSong: `muted_parts` only when not empty, no hint
- [X] T016 [US3] Planted fault patch C:/GIT/MidiGenesis-tmp/spec-handover/planted-4292-mcp-silent.patch (reverse of T015), `git apply --check` (reader PL, 2026-12-24: plant log spec-handover/MG-4292-plants-run-2026-12-24/planted-4292-mcp-silent.log: applied, mcp.mg4292.muted_part fails; baseline-ee3613dc.log 5 of 5 passed)

## Phase 6: User Story 4 - mgl compile (Priority: P4)

**Goal**: `mgl compile --base SONG --out OUT.mid` names a locked muted part it writes.

**Independent Test**: `cli.mg4292.muted_part` (mgl part).

- [ ] T017 [US4] Red test, mgl part of tests/cmake/mg4292_muted_part_cli.cmake: a base project whose "PAD" track is locked and muted, a plan with TRACK PAD; `mgl compile plan.mgl --base base.mgproj --out out.mid` prints "muted_part: track N 'PAD' ... so it plays there" before "wrote "; with the base unmuted no line, and out.mid is byte for byte the out.mid of the unmuted base
- [ ] T018 [US4] Fix src/cli/mgl_cli.cpp compile: print `muted_part: <line>` (no hint) on std::cout before the "wrote" line
- [X] T019 [US4] Planted fault patch C:/GIT/MidiGenesis-tmp/spec-handover/planted-4292-mgl-silent.patch (reverse of T018), `git apply --check` (reader PL, 2026-12-24: plant log spec-handover/MG-4292-plants-run-2026-12-24/planted-4292-mgl-silent.log: applied, cli.mg4292.muted_part fails; baseline-ee3613dc.log 5 of 5 passed)

## Phase 7: Polish

- [ ] T020 [P] docs/cli/README.md: one sentence each for `studio export`, `studio snapshot`, `midigenesis_ws export`, `mgl compile`
- [ ] T021 [P] docs/mcp/README.md: `muted_parts` for export.midi, export.musicxml (:871-872) and song.export (:1017)
- [ ] T022 [P] docs/guides/professional.md: one sentence at File > Export production MIDI (:217) and the bundle (:365)
- [ ] T023 Send a77082abc298e8674 the branch, tip, regex and "new configure needed" (new test files); tick tasks only from its build log

## Dependencies

- T001 before every fix; T002 before T005.
- US1 (T003-T006), US2 (T007-T013), US3 (T014-T016), US4 (T017-T019) are independent of each other after T001-T002;
  the lead's order is US1, US2, US3, US4.
- Each red test is committed before its fix; each patch after its fix.
- T020-T022 after the fixes; T023 last.

## Parallel Opportunities

- T020, T021, T022 touch different pages.
- The red tests T003, T007, T014 are in different files (T008 and T017 share one driver file and are written in turn).

## Implementation Strategy

MVP: T001-T006 (the window, most used). Then US2, US3, US4 in order, each a red test commit, a fix commit and a patch.

## Phase 8: Convergence

- [ ] T024 [US1] Red test in tests/gui/test_mg4292_muted_part_window.cpp: Guided export (`w.exportAssistant()`, `run()`) of the song with Pad muted shows the MIDI line in its status text (`planText()`), and with "Leave out muted tracks" ticked the left-out line; the same song unmuted shows neither, per US1/AC2 (missing)
- [ ] T025 [US1] Name each muted part in the Guided export's status text after a run in src/gui/export_assistant_dialog.cpp (`mutedPartLines(comp, ch.excludeMuted, false)`, one line each after the register check line), per US1/AC2 and FR-002 (missing)
- [X] T026 [US1] Extend C:/GIT/MidiGenesis-tmp/spec-handover/planted-4292-window-silent.patch with the reverse of T025 and check it with `git apply --check`, per SC-004 (partial) (reader PL, 2026-12-24: plant log spec-handover/MG-4292-plants-run-2026-12-24/planted-4292-window-silent-2026-12-24.log: the applied copy holds the export_assistant_dialog.cpp lines, test_mg4292_muted_part_window fails; baseline-ee3613dc.log 5 of 5 passed)
- [ ] T027 [US2] tests/cli/ws_provider/test_mg4292_ws_album_export.cpp (backlog.mg_4292.ws_album_export) and src/cli_ws/ws_cli.cpp: `midigenesis_ws album export` names each muted part with the album track id, per US2/AC4 and FR-008 (reader II 1)
- [ ] T028 [US4] tests/cmake/mg4292_muted_part_cli.cmake (song part) and src/cli/main.cpp: `shape`, `beat-feel`, `kick-lock`, `harmonize`, `restyle`, `pipeline --project --out`, `song-from-source` and `av` name each muted part, per US4/AC2 and AC3 (reader II 2)
- [ ] T029 docs/cli/README.md: one sentence for these commands and one for `midigenesis_ws album export`
- [X] T030 Patches C:/GIT/MidiGenesis-tmp/spec-handover/planted-4292-song-commands-silent.patch and planted-4292-ws-album-silent.patch, checked with `git apply --check`, per SC-004 (reader PL, 2026-12-24: plant log spec-handover/MG-4292-plants-run-2026-12-24/planted-4292-song-commands-silent.log (cli.mg4292.muted_part fails) and planted-4292-ws-album-silent.log (backlog.mg_4292.ws_album_export fails), both applied; baseline-ee3613dc.log 5 of 5 passed)
- [ ] T031 tests/cmake/mg4292_muted_part_cli.cmake: the plan of the mgl part names an engine that exists (`pad_voice_led`)
