# Tasks: A promotion names what changed in the song since the draft (MG-4737)

**Input**: Design documents from `specs/4737-mg-4737-promotion-names-changed-song/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/promotion-report.md, quickstart.md

**Tests**: wanted, one per route, each with its fault put back.

## Phase 1: Setup

- [ ] T001 Register the new checks in tests/cli/CMakeLists.txt, tests/workspace_bridges.cmake or tests/gui/CMakeLists.txt, where their neighbours are

## Phase 2: Foundational

- [ ] T002 Newer notes that go: `sameNotes`, `hasNoneOfTheChanges`, `newerNotesGone`, `describeNotesGone` in src/workspace/older_version.cpp (FR-009)
- [ ] T003 `stalePartsSinceDraft` in src/workspace/stale_parts.cpp; there, tracks on the percussion channel follow no chord and no key; `staleParts` of a merge keeps going by the role alone (FR-002, FR-008)
- [ ] T004 `mergePlanKey` in src/workspace/selective_merge.cpp, shared with the merge (FR-003)
- [ ] T005 `changedSinceDraft`, its sentences and report fields in src/workspace/changed_since_draft.cpp; `stagePromotion` fills `StagedPromotion::changed` (FR-001 to FR-003, FR-006, FR-009)
- [ ] T020 The search in src/workspace/changed_since_draft.cpp looks at all of the last 50 versions and keeps the oldest that fits; it reads none when the result has every note of the song, and `checkProposal` in src/workspace/stale_parts.cpp leaves it out (FR-009)

## Phase 3: User Story 1 - Promoting by command or MCP names the change (P1)

**Independent Test**: the planted song is promoted by each route; the part, the bars and the plan's change are named

- [ ] T006 [US1] Report fields for promotions in src/workspace/merge_action.cpp; merge reports unchanged (FR-004, FR-008)
- [ ] T007 [P] [US1] Output schemas in src/mcp/tools/song_workspace_tools.cpp and src/cli/studio/studio_branch.cpp
- [ ] T008 [P] [US1] Text output in src/cli_ws/ws_cli.cpp
- [ ] T009 [US1] Checks of MCP, `studio branch promote` and `studio proposals accept` in tests/cli/studio/reports/changed_since_draft_check.cpp
- [ ] T010 [US1] Check of `midigenesis_ws promote`, text and JSON, in tests/workspace_qt/test_mg4737_ws_promote.cpp

## Phase 4: User Story 2 - The studio window names the change (P1)

**Independent Test**: each window action on the planted song shows the part and the bars

- [ ] T011 [US2] The window's sentences in src/gui/promotion_notice.cpp
- [ ] T012 [US2] Promote candidate (src/gui/mainwindow.cpp), Accept part (src/gui/candidate_decisions_panel.cpp), A/B panel (src/gui/compare_dock.cpp)
- [ ] T013 [US2] Run controls: `draftChanges` and `PromotionSummary::changed` in src/orchestration/collaborative_mode.cpp, the question in src/gui/session_controls_bar.cpp, the wiring in src/gui/studio_shell.cpp
- [ ] T014 [US2] Checks of the four window actions in tests/gui/test_mg4737_promotion_window.cpp

## Phase 5: User Story 3 - Newer notes do not disappear unseen (P1)

**Independent Test**: a draft made from an older score with the newest token names the newer notes before anything is promoted

- [ ] T015 [US3] The old-score case for every route in the three test files of T009, T010 and T014, read before the promotion (FR-009, SC-005)
- [ ] T021 [US3] The same after a change back and after an undo as the last step: tests/core_standalone/changed_song_fixture.h, used by the test files of T009, T010 and T014 (FR-009, SC-005)
- [ ] T022 [US3] Promote draft promotes exactly the versions its question was about: `PromotionShown` in src/orchestration/collaborative_mode.cpp and src/orchestration/autonomy/autonomous_mode.cpp, held in src/gui/studio_shell.cpp; waiting edits are stored before the question; the refusal in src/gui/session_controls_bar.cpp (FR-010)
- [ ] T023 [US3] Checks in tests/gui/test_mg4737_promotion_window.cpp: the draft (refused) or the song (asked about, MG-5308) moves while the question is open; a waiting edit is part of the song asked about (FR-010)

## Phase 6: User Story 4 - No warning without a cause (P2)

**Independent Test**: unchanged songs and unrelated changes give no new field and no new sentence

- [ ] T016 [US4] Silent cases in tests/cli/studio/reports/changed_since_draft_check.cpp: unchanged song, other bars, drums, same change on both sides, detached plan, a rewritten part, a wholly new song (FR-007)
- [ ] T024 [US4] In the same file: an old score with one of the newer notes is not named (FR-009); a track on the percussion channel is named in a merge report as before and not in a promotion (FR-008)

## Phase 7: Polish

- [ ] T017 Put one fault back per route, see its check fail, take it out again (SC-004)
- [ ] T025 Put these faults back, see the checks of T021 and T023 fail, take them out again: the search ends at the first version that does not fit; the promotion does not compare the versions shown (SC-006)
- [ ] T018 Run the area suites: workspace, MCP, studio and window
- [ ] T019 List the new visible wording for the owner in the report to the lead

## Dependencies

T002 to T005 and T020 come before everything else. US1 and US2 are independent of each other. US3 and US4 extend the checks of US1 and US2.

## Parallel example

T007 and T008 change different files.

## Implementation strategy

The foundation and US1 already end the silence of the command routes; the window follows.
