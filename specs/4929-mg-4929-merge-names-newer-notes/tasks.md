# Tasks: A merge names the newer notes that it takes out (MG-4929)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/merge-report.md](contracts/merge-report.md)

A task is ticked only from a build or test log. Nothing is built on this branch before the shared build.

## Phase 1: Setup

- [ ] T001 Register the new checks in `tests/cli/studio/reports/reports.cmake` and `tests/cli/CMakeLists.txt`

## Phase 2: Foundational (blocks all stories)

- [ ] T002 `newerNotesOfMerge` and the words for a merge in `include/midigenesis/workspace/changed_since_draft.h` and `src/workspace/changed_since_draft.cpp`

## Phase 3: User Story 1 - the merge says what goes (P1)

**Goal**: the three command routes name it. **Independent test**: `cli.mg4929.*`

- [ ] T003 [US1] Modes `mcp_merge` and `branch_merge` in `tests/cli/studio/reports/changed_since_draft_check.cpp`, preview and applied, with the unchanged song
- [ ] T004 [US1] The same for `midigenesis_ws merge`, text and JSON, in `tests/workspace_qt/test_mg4737_ws_promote.cpp`
- [ ] T005 [US1] The report of a merge in `src/workspace/merge_action.cpp`; the output schemas in `src/mcp/tools/song_workspace_tools.cpp` and `src/cli/studio/studio_branch.cpp`

## Phase 4: User Story 2 - the window follows the answers (P1)

**Independent test**: `test_mg4929_merge_window`

- [ ] T006 [US2] Test in `tests/gui/test_mg4929_merge_window.cpp`: after Prepare, after Merge, limited to another track, a changed answer, an unchanged song
- [ ] T007 [US2] The text in `src/gui/merge_dialog.h`, `src/gui/merge_dialog.cpp` and `src/gui/promotion_notice.cpp`

## Phase 5: User Story 3 - no store over an unseen change (P2)

**Independent test**: `cli.mg4929.stale_writers`

- [ ] T008 [US3] Mode `stale_writers` in `tests/cli/studio/reports/changed_since_draft_check.cpp`: an import on a version that is no longer the newest; case A6 of `tests/cli/studio/script/studio_script_core_check.cpp` also at the last moment;
  `createKeepsAChangeOfTheLastMoment` in `tests/gui/test_ai_verbs_gui.cpp`: Apply in the AI panel, with a version that arrives between its check and its store
- [ ] T009 [US3] `baseToken` of `importChart` in `src/workspace/chart_project.cpp`, given by `src/gui/ai_verb_panel.cpp`; the script stores through the bridge it checked in `src/cli/studio/studio_script.cpp`

## Phase 6: Polish

- [ ] T010 The planted fault (no report of newer notes, no version in the import; a patch outside the repository) turns the tests of T003, T004, T006 and T008 red; taken back, green
- [ ] T011 Run the merge, promotion, AI verbs and script suites
- [ ] T012 Correct the note on the window in an amendment of MG-1621 (`specs/1621-mg-1621-song-workspace-musician-guard-part-3/amendments/001-window-has-its-own-merge.md`)

## Dependencies

T002, then US1 and US2; US3 is independent.

## Parallel opportunities

US3 touches other files than US1 and US2.

## Implementation strategy

US1 first; it covers three of four routes.
