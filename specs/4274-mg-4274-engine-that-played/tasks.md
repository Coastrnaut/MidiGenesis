# Tasks: Every reply names the engine that played (MG-4274)

**Input**: plan.md, spec.md, research.md, data-model.md, contracts/engine-swaps.md

**Tests**: written first for each place. A box is ticked only from a log of a build or a test run.

## Phase 1: Setup

- [ ] T001 Register the check `core.engine_that_played.*` (one test for each case) in tests/workspace_bridges.cmake and the script `cli.auto_engine_swaps` in tests/cli/CMakeLists.txt

## Phase 2: Foundational

- [ ] T002 Test of the list itself (sentence, silent entry, no field without a swap, writing over a part of the bars) in tests/core_standalone/engine_that_played_check.cpp, case `list`
- [ ] T003 The list, its sentence, its writer and the writing over in include/midigenesis/generators/engine_swap.h and src/generators/engine_swap.cpp
- [ ] T004 Bars and reason in the fallback rows, and `engineSwaps` of a compile, in include/midigenesis/mgl/compiler.h and src/mgl/compiler.cpp

## Phase 3: User Story 1 - A tool call says which engine played (P1)

**Goal**: every tool that compiles or edits lists the swaps. **Independent test**: cases `tools_song`, `tools_project`, `tools_silent`, `tools_plain`.

- [ ] T005 [US1] Tests over the tool server: open_project, create_song, revise_song, commit_song, candidate.create, edit.preview, edit.apply, generator.apply, rhythm.apply, mgl.compile_candidate for both targets, a silent part, and the same calls without a swap, in tests/core_standalone/engine_that_played_check.cpp
- [ ] T006 [US1] Swaps of the written bars in the edit receipt, empty when refused, in include/midigenesis/mgl/transaction.h and src/mgl/transaction.cpp
- [ ] T007 [US1] Swaps kept with project, candidate, proposal and song in include/midigenesis/mcp/workspace.h and src/mcp/workspace.cpp, and with a loaded plan in include/midigenesis/orchestration/workbench.h and src/orchestration/workbench.cpp
- [ ] T008 [US1] The field and its description, "at most 200 entries", the full number beside it (T025), in src/mcp/tools/tool_support.h, workspace_tools.cpp, edit_tools.cpp, generator_tools.cpp, rhythm_tools.cpp and authoring_tools.cpp

## Phase 4: User Story 2 - The best of several versions wins under its true name (P1)

**Goal**: each version of a comparison names the engine that played. **Independent test**: cases `search_tool`, `evolution`, `benchmark` (cell and lab arm) and the script of best of n.

- [ ] T009 [US2] Tests of the search tool, of batch, crossing, change and campaign, of the benchmark cell and of the lab arm in tests/core_standalone/engine_that_played_check.cpp
- [ ] T010 [P] [US2] Test of `studio auto run --arm best-of-n` with and without a swap in tests/cli/auto_engine_swaps.cmake
- [ ] T011 [US2] Swaps in each gene and each kept version in src/mcp/tools/evolution_tools.cpp
- [ ] T012 [P] [US2] Swaps of each version and of the winner in src/cli/studio/studio_auto.cpp
- [ ] T013 [US2] Swaps through batch, crossing and change in include/midigenesis/evolution/evolution.h and src/evolution/evolution.cpp, and in the records of src/evolution/campaign.cpp and src/evolution/staged_campaign.cpp
- [ ] T014 [P] [US2] Swaps in a benchmark cell, written and read again, in include/midigenesis/evolution/comparative_benchmark.h and src/evolution/comparative_benchmark.cpp
- [ ] T015 [US2] Swaps in the result of a lab arm in include/midigenesis/evolution/lab_commands.h and src/evolution/lab_commands.cpp

## Phase 5: User Story 3 - The song generator's own report is right (P2)

**Goal**: the report names the engine that played. **Independent test**: case `song_report`.

- [ ] T016 [US3] Test of the report with all, some and no sections swapped, and of the unchanged saved text, in tests/core_standalone/engine_that_played_check.cpp
- [ ] T017 [US3] Bars of a fallback and the engines that played in include/midigenesis/generators/song.h and src/generators/song.cpp

## Phase 6: Polish

- [ ] T018 Planted faults outside the repository: a dropped list in the edit receipt, the asked engine named as the one that played, all swaps of the inner compile reported by an edit, a crossing that keeps the first parent's list. Each must make a named case fail
- [ ] T019 Run the new tests red on the code before the change and green after it, then the tests of the touched areas. Make one song with a swap with the program from before and with the new one: the MIDI bytes are equal (FR-011, SC-004)
- [ ] T020 Renew tests/fixtures/mcp/interop/tools.catalog.txt with cmake/goldens_update.cmake, class `mcp`, after a build
- [ ] T021 Describe the field for people in docs, where the tools and the engine limits are described

## Dependencies

- T002 to T004 before everything else. T006 before T007, T007 before T008 and T011. T017 before T013 to T015 (they read the bars).
- Stories 1 and 3 are independent of each other. T010, T012 and T014 can be done beside the others.

## Implementation Strategy

First the list and story 1; it already ends the false success in the tools. Then story 3, because story 2 reads its report, then story 2.

## Phase 7: Convergence

- [ ] T022 After a build, make the same tool calls, best of n, lab arm and benchmark cell without a swap with the program from before and with the new one, and compare the whole answers (without random ids and times); today the tests only show that the field is absent, per SC-002, FR-010, US1/AC4, US2/AC4, US3/AC3 (partial)
- [ ] T023 Show in a whole evolution that a phrase written again by its named engine loses the old entry (src/evolution/evolution.cpp, after `mutate`), or record why this cannot come up; today only the function and the named bars are tested, per FR-007, US2/AC3 (partial)

## Phase 8: The number of swaps (ruling of 2026-12-23, FR-014 to FR-017)

**Goal**: "no swap" and "nobody looked" can be told apart. **Independent test**: the cases `list`, `one_section`, `tools_plain`, `search_tool`, `evolution`, `benchmark` and the script of best of n. T024 before T025 to T029.

- [ ] T024 [US1] Tests first in tests/core_standalone/engine_that_played_check.cpp: the number in both writers' cases (`list`), 0 in every plain tool answer and in none of the pinned results, and the new case `one_section` (one song with a swap in section B only, one without; both revisions as made by the program before), registered in tests/workspace_bridges.cmake
- [ ] T025 [US1] `engine_swap_count` in `addEngineSwaps`, the list alone in `addEngineSwapList`, no `engine_swaps_total`, in include/midigenesis/generators/engine_swap.h and src/generators/engine_swap.cpp; the description of the number in src/mcp/tools/tool_support.h
- [ ] T026 [US1] The number also when generator.apply reads the music around the region, where the named engine plays or the call fails, in src/mcp/tools/generator_tools.cpp
- [ ] T027 [US2] The full number for each gene of a version whose edit was carried out, none for one that was refused, in src/mcp/tools/evolution_tools.cpp
- [ ] T028 [US2] Number for each version made by best of n and for the winner, none for other kinds of runs, in src/cli/studio/studio_auto.cpp; the four pinned results keep the list alone in src/evolution/comparative_benchmark.cpp, campaign.cpp, staged_campaign.cpp and lab_commands.cpp
- [ ] T029 [P] [US2] Best of n over the two songs of `one_section`: number for each version, and the hashes of the kept songs as before, in tests/cli/auto_engine_swaps.cmake
- [ ] T030 The number and the meaning of 0 in docs/guides/engines.md
- [ ] T031 Planted faults outside the repository: a 0 without a look (other kinds of runs), a number in a pinned result, no number without a swap. Each must make a named case fail

## Phase 9: Convergence

- [ ] T032 Show in the search that a version whose edit was refused gives no number (src/mcp/tools/evolution_tools.cpp, `carriedOut`), or record that no gene can lead to a refused edit, per SC-005 (partial)

## Phase 10: The whole-song draft (fault found by the independent reader)

**Goal**: `song.compose_draft` names the engine that played. **Independent test**: the cases `compose_draft` and `draft_review`. T033 before T034 to T036.

- [ ] T033 [US1] Tests first in tests/core_standalone/engine_that_played_check.cpp, registered in tests/workspace_bridges.cmake: one draft with a swap, one without, one with review rounds, each with the content hash of before; a part that was not written; the bars a kept round wrote again (`compose_draft`, `draft_review`), and one entry when the same engine stands in again (`list`)
- [ ] T034 [US1] The generator's report kept and the list of the proposed version in include/midigenesis/orchestration/full_song_workflow.h and src/orchestration/full_song_workflow.cpp; the bars of a kept round in durable_critique.h and .cpp; one entry for a repeated swap in src/generators/engine_swap.cpp
- [ ] T035 [US1] List and number in the answer and its description in src/mcp/tools/song_workspace_tools.cpp
- [ ] T036 Which version the list describes in docs/guides/engines.md
- [ ] T037 Planted faults outside the repository: the generator's report not handed on, a kept round that changes nothing in the list, a part not written that is still told. Each must make `compose_draft` or `draft_review` fail

## Phase 11: Convergence

- [ ] T038 After a build, find a draft in which a kept review round changes a swap (new engine, or the swap gone) and show it through the tool; today the step is tested on the review itself and on the tool with a round in another section, per FR-004 (partial)

## Phase 12: Convergence

- [ ] T039 A locked track of the song below the plan is no swap: its rows leave the list, the number and the warnings in src/mgl/compiler.cpp; test: case `locked_track` in tests/core_standalone/engine_that_played_check.cpp, registered in tests/workspace_bridges.cmake. Written, not yet built or run; per FR-002, FR-016 (partial)
- [ ] T040 The planted fault planted-4274-locked-track-named.patch makes the case `locked_track` fail, and the two faults made again for the merged studio_auto.cpp (winner-silent, zero-without-look) make `cli.auto_engine_swaps` fail, per FR-002, FR-005, FR-014 (partial)
