# Tasks: MG-3299 Seven asks the full review kept near MG-1076

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/analyze-seeds-rows.md](contracts/analyze-seeds-rows.md), [quickstart.md](quickstart.md)
**State**: spec ahead. Nothing is implemented; every box stays open until built and run in a shared round. Tests first (FR-008); plants live in the tests only.
**Test names**: `backlog.mg3299.ac0N_*` (regex `^backlog\.mg3299\.ac0[1-7]_`), registered in tests/qt/CMakeLists.txt (studio, pattern of line 954) or the core/CLI lists named per task.

## Phase 1: Setup

- [ ] T001 Register the ledger names in tests/qt/CMakeLists.txt beside backlog.r8_516.ac03_shortcut_refusals (line 954, same TIMEOUT and ENVIRONMENT): `backlog.mg3299.ac01_shortcuts_unique` (`mg_studio_tests test_keyboard_action_map defaultMapHasNoConflictsAndKnownFixes`), `backlog.mg3299.ac01_shortcuts_listed` (`... referenceTableMatchesLiveMap`), `backlog.mg3299.ac02_panel_resize_keys` (`mg_studio_tests test_panel_resize_keys`), `backlog.mg3299.ac04_cues_13_tracks` (`mg_studio_tests test_noncolor_cues cuesAt13Tracks`), `backlog.mg3299.ac05_quantize_ends_panel` (`mg_studio_tests test_midi_recording quantizeEnds`, tests/gui/test_midi_recording.cpp), `backlog.mg3299.ac06_header_play_source` (`mg_studio_tests test_header_play_source`); AC-3 and AC-7 names in T012 and T016

## Phase 2: User Story 1 - Resize a panel without a mouse (P1, AC-2)

- [ ] T002 [US1] Write tests/gui/test_panel_resize_keys.cpp (offscreen studio window): focus a control in the Tracks dock, trigger "Panel wider" through Alt+V and its access key, assert the dock width grew by 40 (or reached its maximum) and the focus widget is unchanged; "Panel narrower" back; "Panel taller/shorter" on a bottom dock; no focused dock → status "No docked panel has the focus" and no size change; a floating dock and a dock at its limit refused with their messages; the four actions appear in the MG-527 key map with no conflict. Plant `MG_TEST_PLANT=resize-noop`: the test replaces the action's handler with one that does nothing and expects the first case to fail
- [ ] T003 [US1] In src/gui/mainwindow.cpp, View menu (line 1168): add `actionPanelWider`, `actionPanelNarrower`, `actionPanelTaller`, `actionPanelShorter` ("Panel &wider", "Panel &narrower", "Panel &taller", "Panel &shorter"; access keys checked free in the View menu), no default key; handler per plan §AC-2 (`resizeDocks`, 40 px, refusals in the status bar)

## Phase 3: User Story 2 - Tracks stay apart without colour at 13 tracks (P1, AC-4)

- [ ] T004 [US2] Add a Qt-free check of `trackStyle` for 13 tracks (ids 0..12; ids {0, 48, 1..11}) and 49 tracks (ids 0..48) to tests/core_standalone/pianoroll_palette_check.cpp and the slot `cuesAt13Tracks` to tests/gui/test_noncolor_cues.cpp: no two of up to 48 tracks share colour and pattern; ids 0..47 in order give today's patterns; all 13 number labels drawn. Plant: the old id-only rule must fail the {0, 48} case
- [ ] T005 [US2] In src/pianoroll/palette.cpp and include/midigenesis/pianoroll/palette.h add the overload taking the song's ordered track ids (pattern = earlier same-colour count mod 4; colour unchanged); keep the old overload; pass the composition's track order from the layered roll's caller in src/gui/pianoroll_raster.cpp

## Phase 4: User Story 3 - Quantise a take's ends and keep its legato (P2, AC-5)

- [ ] T006 [US3] Add the four scenarios of spec US3 plus the edge cases (one note, equal starts, a start moved past the next) to tests/core_standalone/midi_recording_check.cpp (Qt-free) and the slot `quantizeEnds` to tests/gui/test_midi_recording.cpp; ends off must equal today's quantised take byte for byte. Plant: snap-only ends in the test must fail scenario 1 or 2
- [ ] T007 [US3] In src/midi/recording.cpp:87-98 and include/midigenesis/midi/recording.h add `bool ends = false` to `quantizePreview` with the rule of plan §AC-5; in src/gui/midi_recorder.{h,cpp} pass it through `quantizedPreview` and `keep`; add the "Quantize &ends" check box (off) next to the strength in the record panel

## Phase 5: User Story 4 - One call, a result per seed (P2, AC-7)

- [ ] T008 [US4] In tests/core_standalone/r6_seed_variance_check.cpp add a planted realiser failing at seed 2 of 3: three rows in order, row 2 has its error, statistics over seeds 1 and 3, `failed` 1; all failing → the call fails with seed 1's error; one seed unchanged; JSON per contracts/analyze-seeds-rows.md (`failed` absent when 0). Plant: a copy that drops failed rows must fail the row-count assertion
- [ ] T009 [US4] In include/midigenesis/analysis/registry_report.h and src/analysis/registry_report.cpp change `seedVariance` (rows with `errors`, `failed`; fail only when every seed failed) and `seedVarianceToJson`; update the header comment that says "there is never a partial result"
- [ ] T010 [US4] In src/cli/studio/studio_album_export.cpp:588-591 keep the per-seed rows instead of failing on the first error; exit rule per the contract
- [ ] T011 [US4] Update docs/lab/engineering/rounds/round6/contracts/album-export-analyze.md with the contract's rows and exit rule
- [ ] T012 [US4] Register `backlog.mg3299.ac07_seed_rows` on the program of T008 (registered at tests/registry_report.cmake:14); cli.r6_studio_analyze_seeds must pass with its goldens unchanged

## Phase 6: User Story 5 - The shown head is what is stored and played (P3, AC-6)

- [ ] T013 [US5] Write tests/gui/test_header_play_source.cpp: commit an edit; the header token, the stored head and the revision Transport > Play reads are equal; audition a candidate from the candidate browser: the header reads "auditioning candidate <short hash> on <base revision>" and the played notes are the candidate's; stopping by the transport and by closing the candidate shows the head again. Plant: the test reads the header token captured before the commit and expects the equality with the stored head to fail
- [ ] T014 [US5] Only where T013 fails on the current build: add the audition text to src/gui/project_header_bar.cpp and the source token to the transport; record in this file which parts were already met

## Phase 7: User Story 6 - The saved key works in the command line (P3, AC-3)

- [ ] T015 [US6] Write tests/gui/key_ring_cross_front_end_check.cpp: with `MIDIGENESIS_KEYRING_TEST_PREFIX=MidiGenesis/test/mg3299/`, save a synthetic key through the studio's key path (as tests/gui/claude_key_routes_check.cpp), run `midigenesis_ws studio keys list` with the same prefix: label listed, exit 0, no prompt, the key text in no output and no file written; remove the test entry afterwards; a missing credential store fails with its reason. Plant: the same run with another test prefix must not list it
- [ ] T016 [US6] Register `backlog.mg3299.ac03_saved_key_cli` for T015 in tests/qt/CMakeLists.txt with the `midigenesis_ws` path as an argument

## Phase 8: Polish

- [ ] T017 After the shared build: run `^backlog\.mg3299\.ac0[1-7]_` and the unchanged suites `^(test_keyboard_action_map|test_noncolor_cues|cli\.r6_studio_analyze_seeds)$`; each planted copy is caught
- [ ] T018 Converge: a table of AC-1..AC-7, FR-001..FR-008 and SC-001..SC-003 to code line and assertion, by hand

## Dependencies and parallel work

- T001 first. The stories are independent: US1 (T002-T003), US2 (T004-T005), US3 (T006-T007), US4 (T008-T012), US5 (T013-T014) and US6 (T015-T016) touch disjoint files except tests/qt/CMakeLists.txt (T001, T016), so they can run in parallel by story.
- Proposed split (plan): part A = US1, US2, US5 plus AC-1; part B = US3, US4, US6.

## Implementation strategy

AC-1 (names only) and US1/US2 first (P1), then US3/US4, then US5/US6. Each story ends with its own test passing and its plant caught.
