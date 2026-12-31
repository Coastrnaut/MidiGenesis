# Tasks: A drum row that stops in the middle of a bar is filled with rests and named (MG-4253)

**Input**: Design documents from `specs/4253-mg-4253-drum-row-that-stops-mid-bar-is-filled/`

**Tests**: requested by the ledger acceptance; every test names its planted fault.

## Phase 1: Setup

- [X] T001 With a build from before this change, confirm the refusal and record the MIDI hashes of made-up rows filled with dots (36 and 33 steps in 4/4, 46 in 7/8, both dialects)

## Phase 2: Foundational

- [X] T002 Add `ReadOptions::wholeDrumRows` and `ExpandOptions::wholeDrumRows` in `include/midigenesis/mgl/chart.h`; read the row, count its bars and give the finding in `src/mgl/chart_reader.cpp`; pass the option on in `src/mgl/chart_smf.cpp` (FR-001 to FR-005)
- [X] T003 Give the new wording the code `chart.count.bar_steps` as a warning in `src/mgl/chart_codes.cpp`; the old wording stays an error
- [X] T004 Add `CheckOptions::wholeDrumRows` and `ChartCheck::rules()` in `include/midigenesis/mgl/chart_check.h` and `src/mgl/chart_check.cpp`; use the version in the check's JSON and the corpus table (FR-006)

## Phase 3: User Story 4 - What was decided before stays decided (P1)

**Goal**: joins and re-proofs keep their results. Placed first because the change must not be merged without it.

**Independent test**: join cases and re-proofs with such a row, compared with results recorded before the change.

- [X] T005 [US4] Both readers in `src/ai/factory/factory_join.cpp` read with `wholeDrumRows` through one named constant; a commit of its own (FR-012)
- [X] T006 [US4] Write `tests/core_standalone/factory_filled_row_check.cpp` and register `core.factory_filled_row` in `tests/core/CMakeLists.txt`: a joined song with such a row is held with today's words; two readings of which one has such a row are decided as today; planted fault: T005 left out
- [X] T007 [US4] Add `PostOptions::wholeDrumRows` in `include/midigenesis/orchestration/factory_post.h` and use it in `src/orchestration/factory_post.cpp`; set it in `src/orchestration/factory_reprove.cpp` from the archived rules version, and for the archived judgement of a harness song (FR-013)

## Phase 4: User Story 1 - One short drum row doesn't cost the whole song (P1)

**Independent test**: export the row and the filled row, compare the MIDI.

- [X] T008 [US1] Print the warning with severity and code in `src/cli/main.cpp` (`midi-export`) (FR-003, FR-007)
- [X] T009 [US1] Write `tests/mgl/chart_filled_row_check.cpp` and register `core.chart_filled_row` in `tests/mgl/CMakeLists.txt`: both dialects, chart versions 1 to 3, 4/4 and 7/8, step sizes 0.5 and 1.3333, extra steps that are rests, several rows, over 64 bars, G line still refused, rules version, old reading with the option
- [X] T010 [US1] Write `tests/cli/chart_filled_row.cmake` part 1 and register `cli.chart_filled_row` in `tests/cli/CMakeLists.txt`: exports with the recorded hashes, `--strict-warnings`, a song without such a row unchanged

- [X] T018 [US1] Extend the existing test of the AI clients' tools `chart.export_midi` and `chart.check`: a made-up row of 36 steps exports with the warning and is accepted (FR-006)

## Phase 5: User Story 2 - A possible miscount is pointed out (P1)

**Independent test**: export a row of 33 steps and read the warning.

- [X] T011 [US2] "1 step over (maybe a miscount)" in `src/mgl/chart_reader.cpp`, checked in `tests/mgl/chart_filled_row_check.cpp` and `tests/cli/chart_filled_row.cmake`: 33 steps have it, 36 and 47 don't (FR-004)

## Phase 6: User Story 3 - The warning stays with the song (P2)

**Independent test**: post, deliver and list a made-up song.

- [X] T012 [US3] Write `remarks` in `post.json` and in the `scores` event, and the index note, in `src/orchestration/factory_post.cpp`; print the remarks in `src/cli/factory_post_cli.cpp` (FR-008, FR-009)
- [X] T013 [US3] Give `SongRow` the remarks in `include/midigenesis/orchestration/factory_songs.h` and `src/orchestration/factory_songs.cpp`; show count and texts in `src/gui/factory_panel.cpp` (FR-010)
- [X] T014 [US3] `tests/cli/chart_filled_row.cmake` part 2: post, record, event log, stored reply equal to the reply, deliver with an index, a song without such a row unchanged; re-proof of a song posted now; the archived record from before and the harness song (US4) are in `tests/core_standalone/factory_filled_row_check.cpp`
- [X] T015 [US3] Extend `tests/gui/test_factory_panel.cpp`: the row's text and the notes for a ready song with filled rows; planted fault: the remarks left out of the event

## Phase 7: Polish

- [X] T016 [P] Describe the filling and the warning in `docs/mgl/chart.md` and the output, record, index and studio in `docs/cli/README.md` (FR-014)
- [ ] T017 In the shared build: configure (three new test entries), build, bless the test audit rows, add the core-step rows if the tests run there, regenerate the interface index if it changed, run the tests and the planted faults

## Phase 8: Rebuilds (lead's ruling after the first review)

- [X] T019 [US4] `songReplies()` and the strict reading for several or unknown replies in `src/orchestration/factory_rebuild.cpp` and for later attempts in `src/orchestration/factory_post.cpp`; tests in `tests/core/test_factory_rebuild.cpp` and `tests/cli/chart_filled_row.cmake`; planted fault: the old reading left out (FR-012, FR-016)
- [X] T020 [US4] The warning with pattern and sections from `factory rebuild` in `src/cli/factory_cli.cpp`, in the event, and in `src/gui/factory_panel.cpp`; tests in the same files and in `tests/gui/test_factory_panel.cpp`; planted fault: the warning not printed (FR-016)

## Phase 9: Every other command that accepts such a chart (after the second review)

- [X] T021 [US3] One text for all of them: `filledRowWarnings()` in `include/midigenesis/mgl/chart.h` and `src/mgl/chart_reader.cpp` (FR-017)
- [X] T022 [US3] Print it in `kick-lock`, `chart-extract`, `chart-write`, `chart-morph`, `chart-replace` (`src/cli/main.cpp`), `chart lint` and `chart check --identity` (`src/cli/chart_identity_cli.cpp`), `target` (`src/cli/target_cli.cpp`, `src/analysis/v4_target.cpp`) and `suggest` (`src/cli/suggest.cpp`) (FR-006, FR-017)
- [X] T023 [US3] List it in the results: `src/mgl/chart_writer.cpp`, `src/mgl/chart_identity.cpp`, `src/mcp/tools/mgl_tools.cpp`, `src/orchestration/chart_patch.cpp` (FR-017)
- [X] T024 [US3] Show it in the sentence window, `src/gui/brief_editor.cpp` (FR-018)
- [X] T025 [US3] Tests: `tests/cli/kick_lock.cmake` (planted fault: the warning not printed), `tests/cli/chart_filled_row.cmake` part 5 (planted fault: the warning left out of one command), `tests/mcp/chart_cli_parity_check.cpp`, `tests/mgl/chart_patch_check.cpp`, `tests/core/test_proof_e_flow.cpp`, `tests/gui/test_proof_e_gui.cpp` (planted fault: the line left out of the window)
- [X] T026 [US4] The two join cases that only asked whether the song is held ask for the reason word for word in `tests/core_standalone/factory_filled_row_check.cpp` (FR-012)
- [X] T027 [US3] Describe it in `docs/cli/README.md` (FR-014)
- [X] T028 [US3] FR-006 names the format preview and the refresh from the score too, FR-019 no longer says that they never refused; test both in `tests/mgl/chart_filled_row_check.cpp` (SC-005) **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.chart_filled_row #3954 passed; chart_filled_row_check.cpp:100-118 holds the format preview and the refresh from the score (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))

## Dependencies & Execution Order

- T001 first. T002 to T004 block all stories. T005 needs T002; T006 needs T005.
- T018 is placed in its story and needs T002 to T004. T007 needs T004. T012 needs T007 (same file). T013 needs T012. T014 and T015 need T012 and T013.
- T021 needs T002; T022 to T024 need T021; T025 needs all of them. T017 is still last.
- T016 can be written beside any other task. T017 is last and needs a free build slot.

## Implementation Strategy

US4 and US1 together are the smallest version that may be merged. US2 is one phrase of the same warning. US3 makes the warning last.

## Phase 10: Convergence

- [X] T029 (gate 29 on 25f1369be9, .autonomy/evidence/MG-1807/20261230T185651Z/test-product.log: core.chart_filled_row no. 5247 Passed) Add a gate test that a changed text of a kept chart song that brings a new filled drum row is refused, per FR-019 (partial). Written 2026-12-30 in tests/mgl/chart_filled_row_check.cpp (core.chart_filled_row); open until a gate has run it. The three AI places of the first wording take the row since MG-4260 and name it; core.ai_verbs tests that (newSongWithRemarks, editsWithRemarks)
- [X] T030 (gate 29 on 25f1369be9, .autonomy/evidence/MG-1807/20261230T185651Z/test-product.log: cli.chart_filled_row no. 3952 Passed) Add `midigenesis_ws studio chart check` with a 36-step row to tests/cli/chart_filled_row.cmake part 5 (accepted, row named once; nothing for the dotted row), per FR-006 and SC-005 (partial). Written 2026-12-30; open until a gate has run it
