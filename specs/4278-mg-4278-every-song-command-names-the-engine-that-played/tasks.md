# Tasks: Every song command names the engine that played (MG-4278)

**Input**: Design documents from `/specs/4278-mg-4278-every-song-command-names-the-engine-that-played/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/engine-callers.md, quickstart.md; the shared list of MG-4274

**Tests**: asked for. In each story the test comes first and is red on the program of before.

**Boxes**: a box is ticked only from a log that is named beside it. Code that was written and never compiled keeps its box open.

**Two test plans**: "bass plan" = `bass_walking` in C2..G2 (every seed; the plan check refuses it), "lead plan" = `expect_phrase_arch` in C4..D5 with two
sections of four bars (passes the check; swaps in section B with seed 3, not with seed 1).

## Phase 1: Setup

- [X] T001 Register the new tests: `tests/workspace_bridges.cmake` (core check), `tests/cli/CMakeLists.txt` (commands), `tests/mgl/CMakeLists.txt` (table of callers) **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: mgl.engine_callers #4000, core.engine_callers.* #4299-#4306, cli.engine_swaps_commands #3209 registered and passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))

## Phase 2: Foundational

- [X] T002 Write the checks of the shared texts in `tests/core_standalone/engine_callers_check.cpp`: notice with 0, 1, 3 and 5 swaps; engines of one track in one line; list without reasons **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.engine_callers.texts #4299 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T003 Add the notice, the engines of one track and the list without reasons to `include/midigenesis/generators/engine_swap.h` and `src/generators/engine_swap.cpp` **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.engine_callers.texts #4299 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))

**Checkpoint**: every story can use the texts.

## Phase 3: User Story 1 - The studio window says which engine played (Priority: P1)

**Goal**: after composing, the window names the part, the section and both engines.

**Independent Test**: `ctest -R engine_swaps_window`

- [X] T004 [US1] Write `tests/gui/test_engine_swaps_window.cpp`: plan editor with and without a song workspace (lead plan, seed 3 and seed 1), workbench load and comparison (bass plan), session panel and proposal row; a later plan without a swap clears the notice **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: test_engine_swaps_window #1551 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T005 [P] [US1] Hand the list out of `include/midigenesis/workspace/plan_bridge.h`, `src/workspace/plan_bridge.cpp`; empty after a refusal **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: test_engine_swaps_window #1551 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T006 [US1] Keep the list of the last committed plan in `src/gui/document.h`, `src/gui/document.cpp` and show it after Apply in `src/gui/mgl_editor.cpp` **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: test_engine_swaps_window #1551 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T007 [P] [US1] Show the notice after loading and one line per swap in a comparison in `src/gui/composer_workbench.cpp`; the preview carries the list in `include/midigenesis/orchestration/workbench.h`, `src/orchestration/workbench.cpp` **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: test_engine_swaps_window #1551 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T008 [P] [US1] Carry the list with a staged change in `include/midigenesis/orchestration/state.h`, `src/orchestration/state.cpp` and with a proposal in `coordinator.h`, `coordinator.cpp`; the stored summary stays as it is **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.engine_callers.staged_change #4303 and test_engine_swaps_window #1551 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T009 [US1] Show the notice of the starting plan behind the status and the notice of each proposal behind its summary in `src/gui/composer_session.h`, `src/gui/composer_session.cpp` **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: test_engine_swaps_window #1551 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))

**Checkpoint**: what a person reads after composing is complete.

## Phase 4: User Story 2 - The commands say which engine played (Priority: P1)

**Goal**: every command that makes notes names a swap in its answer.

**Independent Test**: `ctest -R engine_swaps_commands`

- [X] T010 [US2] Write `tests/cli/engine_swaps_commands.cmake`: each command of the contract with a swap and without one; later calls of a song flow; the same plan through the command and the tool gives the same list (FR-016) **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: cli.engine_swaps_commands #3209 and core.engine_callers.same_list #4301 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T011 [P] [US2] `studio plan diff` and `studio plan apply` in `src/cli/studio/studio_plan.cpp` **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: cli.engine_swaps_commands #3209 and core.engine_callers.same_list #4301 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T012 [P] [US2] `studio song create` with attempts and later calls, `studio song status` in `src/cli/studio/studio_song.cpp`, `studio_song_attempts.h`, `studio_song_attempts.cpp` **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: cli.engine_swaps_commands #3209 and core.engine_callers.same_list #4301 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T013 [P] [US2] `studio analyze --seeds` and `studio metrics --seeds` in `src/cli/studio/studio_album_export.cpp`; the list of a plan read as a song in `src/workspace/legacy_import.cpp` and its header **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: cli.engine_swaps_commands #3209 and core.engine_callers.same_list #4301 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T014 [P] [US2] `midigenesis_ws compose` in `src/cli_ws/ws_cli.cpp`, text and JSON **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: cli.engine_swaps_commands #3209 and core.engine_callers.same_list #4301 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T015 [P] [US2] Receipts of `mgl patch` and `mgl fill` in `src/cli/mgl_cli.cpp` **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: cli.engine_swaps_commands #3209 and core.engine_callers.same_list #4301 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T016 [P] [US2] `mgl contrast` and `mgl effects` in `src/mgl/contrast.cpp`, `src/mgl/direction_effects.cpp` and their headers **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: cli.engine_swaps_commands #3209 and core.engine_callers.same_list #4301 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T017 [P] [US2] `mgl fix-preview` in `src/orchestration/fix_preview.cpp`, the staged register fix in `src/orchestration/register_fix.cpp` and their headers **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: cli.engine_swaps_commands #3209 and core.engine_callers.register_fix #4302 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T018 [P] [US2] `midigenesis batch` and `reproduce` in `src/cli/main.cpp`, `src/export/package.cpp`; set of songs in `src/qt/library.cpp` **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: backlog.r8_048.ac01 #1337, test_mg2321_batch_take_origin #1282, core.engine_callers.song_again #4300, cli.engine_swaps_commands #3209 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T019 [P] [US2] Answers of experiments, list only: `src/cli/studio/studio_lab.cpp`, `src/cli/studio/studio_lab_seam_table.cpp`, `src/cli/studio/studio_analyze_seeds.cpp`, `src/orchestration/critique_iteration.cpp`, `src/cli/studio/studio_critique_consistency.cpp`, `src/orchestration/revision_arms.cpp`, `src/composer/album_bible_arm.cpp` **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: cli.engine_swaps_commands #3209 and core.engine_callers.experiments #4306 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T020 [P] [US2] Optional way out in `src/ai/ai.cpp` for the first real caller (reader tick01, 2026-12-24: src/ai/ai.cpp:1612-1625, include/midigenesis/ai/ai.h:381-383, tests/mgl/engine_callers.txt:14; mgl.engine_callers Passed)

- [X] T021 [US2] Add the `generate` cases to `tests/cli/engine_swaps_commands.cmake`: a swap in all sections, in one section only, none **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: cli.engine_swaps_commands #3209 and core.engine_callers.same_list #4301 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T022 [US2] Print `played=` in the line of a track in `src/cli/main.cpp` **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: cli.engine_swaps_commands #3209 and core.engine_callers.same_list #4301 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))

## Phase 5: User Story 3 - A model learns that its draft would not play as asked (Priority: P2)

**Goal**: the answer to a checked or proposed draft names the swap, and in the statistics-only scope no more than allowed.

**Independent Test**: `ctest -R engine_callers`

- [X] T023 [US3] Add the cases of a draft to `tests/core_standalone/engine_callers_check.cpp`: check and proposal, with and without a swap; two songs that differ only in their notes get the same answer in the statistics-only scope **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.engine_callers.draft #4304 and draft_without_notes #4305 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T024 [US3] Carry the list through `src/orchestration/specialists/specialist_util.h`, `specialist_util.cpp` and give it in `src/orchestration/song_tools.cpp` **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: core.engine_callers.draft #4304 and draft_without_notes #4305 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))

## Phase 6: User Story 4 - A new caller cannot stay silent (Priority: P2)

**Goal**: a new caller that reads only errors turns a test red.

**Independent Test**: `cmake -DROOT=. -P tests/mgl/engine_callers.cmake`, without a build

- [X] T025 [US4] Write `tests/mgl/engine_callers.cmake` and `tests/mgl/engine_callers.txt` with every caller **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: mgl.engine_callers #4000, core.engine_callers.* #4299-#4306, cli.engine_swaps_commands #3209 registered and passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))

## Phase 7: User Story 5 - The asked engine is called the asked engine (Priority: P2)

**Goal**: nobody takes the stored engine for the one that played.

**Independent Test**: read the descriptions of the tools and the public page

- [X] T026 [US5] Say "asked engine" wherever the two stored fields are described: `include/midigenesis/core/engine_record.h`, `include/midigenesis/mgl/engine_coverage.h`, `src/mgl/engine_coverage.cpp`, `src/mcp/tools/inspection_tools.cpp`, `src/mcp/tools/arrangement_tools.cpp`, `src/export/package.cpp` (comment only) **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: mcp.tool_catalog_current #701 passed (descriptions in the renewed list); the comments by reading. core/score.h:58, not in this task's list, belongs to MG-4453 (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))

## Phase 8: Polish

- [X] T027 [P] Tell in `docs/guides/engines.md` which commands and places of the window name a swap, and that the stored engine is the asked one **Result**: by reading, reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv): docs/guides/engines.md:162-183
- [x] T028 [P] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: the planted-4278-* patches are there and all applied in the run of 12-24) Write planted faults as patches in `C:/GIT/MidiGenesis-tmp/spec-handover/` (`planted-4278-*.patch`), one for each group of places, and check that each applies
- [X] T029 Build, run `engine_callers|engine_swaps` and the suites of the changed areas; name the log **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: engine_callers, engine_swaps, test_composer_resume_run #1523 and the whole suite green (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [x] T030 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: C:/GIT/MidiGenesis-tmp/spec-handover/MG-4278-plants-run-2026-12-24, every plant red; window-session-silent red as its refreshed patch in test_composer_resume_run and test_engine_swaps_window; run on the code of 12-24, not of today) Run each planted fault and name the log in which its test is red
- [X] T031 Renew the list of tools `tests/fixtures/mcp/interop/tools.catalog.txt` after the last merge that changes a tool **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: mcp.tool_catalog_current #701 passed (descriptions in the renewed list); the comments by reading. core/score.h:58, not in this task's list, belongs to MG-4453 (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [x] T032 (rests on the independent report C:/GIT/MidiGenesis-tmp/closeout/reads-nb0101.md, which read cmp4278/compare.log, sha256 e8fb3258de: 20 of 20 song files equal; of this feature only the count and engine_swaps_by_seed are new) Compare the answers and the saved songs of the program of before and of now for the plans without a swap (SC-003, SC-004); only the number 0 may differ; name the log

## Dependencies

- T003 before all stories. T005 before T006, T011 and T012. T008 before T009 and T024.
- Story 1 comes first. The stories 2 to 5 do not depend on each other; T025 needs the final number of calls in each file, so it is finished last.
- T029 needs a place to build, given by the lead; T030 and T031 come after it.

## Parallel example

T011 to T020 touch different files, except T018 and T022, which both change `src/cli/main.cpp`.

## Implementation strategy

First the texts and the window (T001 to T009): that alone is useful to a person. Then the commands, `generate`, the drafts of a model, the table, the page.

## Phase 9: Convergence

- [X] T033 Show in `tests/gui/test_composer_resume_run.cpp` that a session resumed from its saved records names the swaps of its plan in the panel, and that one without a swap shows only the status, per FR-002 and US1/AC3 (partial) **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: test_composer_resume_run #1523 passed (rows "another engine"; reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T034 Add `studio metrics --seeds` and `studio lab rank` to `tests/cli/engine_swaps_commands.cmake`, each with a swap and without one, per FR-005, FR-006 and SC-001 (partial) **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: cli.engine_swaps_commands #3209 passed (engine_swaps_commands.cmake:123-129, :187-189; reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))

## Phase 10: The field over listed seeds (ruling of 2026-12-23, 07:03 EST)

- [X] T035 [US2] Test: `studio analyze --seeds 1,3` and `studio metrics --seeds 1,3` have one entry for each listed seed, also the seed without a swap; without `--seeds` neither answer has anything about swaps; in tests/cli/engine_swaps_commands.cmake **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: cli.engine_swaps_commands #3209 passed (engine_swaps_commands.cmake:123-129, :187-189; reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T036 [US2] Describe `engine_swaps_by_seed` in src/cli/studio/studio_album_export.cpp (both commands), and in src/cli/studio/studio_analyze_seeds.cpp and src/cli/studio/studio_critique_consistency.cpp with the words that a missing field means no swap **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: governance.r6_studio_catalog_docs #3269 and governance.r6_studio_cli_reference #3270 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T037 Renew the generated command pages command-catalog.md and cli-reference.md in tests/resources/generated/reference/cli/ for the nine commands whose description changed (plan diff, plan apply, song create, song status, analyze, metrics, analyze seeds, critique consistency, lab seam-table); written without a build, so the catalog tests must confirm them **Result**: gate 1 on 336579c95f, C:/GIT/MidiGenesis/.autonomy/evidence/MG-1807/20261223T204027Z/test-release.log: governance.r6_studio_catalog_docs #3269 and governance.r6_studio_cli_reference #3270 passed (reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv))
- [X] T038 [US5] Say in docs/guides/engines.md that the `engines` in the manifest of an exported package are the asked engines, and what a missing `engine_swaps_by_seed` means **Result**: by reading, reader UU (C:/GIT/MidiGenesis-tmp/big-gate-1223/reader-uu-verdicts.tsv): docs/guides/engines.md:162-183

## Phase 11: Convergence

- [x] T039 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB5.md, sha256 3fe5fcf194, read at cd0451833d: tests/mgl/engine_callers.txt:42 and :81, the session plant red; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 1833, 1804, 5296 Passed) After the merge with MG-4262 and MG-3947: the session that compiles over the song's locks still gives the notice at the start and at a resume (src/gui/composer_session.cpp), and the table of callers has session_locks.cpp and the rows of MG-4262 as `tells`; run `test_engine_swaps_window`, `test_composer_resume_run` and `mgl.engine_callers` on the merged branch, with the planted faults of the session and of the table, per FR-002, FR-010, US4/AC2 (partial)
