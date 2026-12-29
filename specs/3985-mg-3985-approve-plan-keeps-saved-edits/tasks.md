# Tasks: Approving an AI plan keeps the edits that the person saved

**Input**: Design documents from `/specs/3985-mg-3985-approve-plan-keeps-saved-edits/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/

**Tests**: Requested by the spec: each acceptance point has a test and a planted fault.

A box is ticked only from a build or test log.

## Phase 1: Setup

- [ ] T001 Register `orch.plan_ai_source` and `gui.ai_song_flow_saved_edit` in `tests/core_standalone` registration and `tests/qt/CMakeLists.txt`

## Phase 2: Foundational

- [ ] T002 Optional `aiPlan` in the first revision, `PlanRecord::aiPlan`, taken over by an alternative, in `include/midigenesis/orchestration/plan_editing.h` and `src/orchestration/plan_editing.cpp` (FR-002)
- [ ] T003 Core check in `tests/core_standalone/plan_ai_source_check.cpp`: stored, read back, inherited, only in the first revision; a plan without it has the same payload fields as before (FR-002, SC-005)

## Phase 3: User Story 1 - Saved edits are in the song (P1)

**Goal**: Approval uses what the editor shows. **Independent test**: `savedEditIsUsed`, `changeAfterSaveIsUsed`, `unsavedAndUntouched`, `alternativeIsUsed`

- [ ] T004 [US1] The Plan editor keeps the AI plan's id through Save, a refused Save and Create alternative, and answers `reviewFor`, in `src/gui/plan_editor_panel.h` and `src/gui/plan_editor_panel.cpp` (FR-001, FR-003)
- [ ] T005 [US1] The review source hands on the editor's answer in `src/gui/studio_shell.cpp`; `approvePlan` uses it in `src/gui/ai_song_flow.cpp` (FR-001)
- [ ] T006 [US1] Tests of the story in `tests/gui/test_ai_song_flow_saved_edit.cpp`, through the window with a scripted provider

## Phase 4: User Story 2 - Another plan is never taken, and never silently replaced (P1)

**Goal**: Approval stops with a reason. **Independent test**: `anotherPlanStops`, `unusableSavedPlanStops`, `editPlanOpensTheAiDraft`

- [ ] T007 [US2] The reasons of FR-010 in `src/gui/plan_editor_panel.cpp`; the stop before every write and send in `src/gui/ai_song_flow.cpp` (FR-004, FR-005, FR-011)
- [ ] T008 [US2] `showsProposedPlan` in `src/gui/plan_card_panel.h` and `.cpp`; Edit plan opens the stored draft in `src/gui/studio_shell.cpp` (FR-007)
- [ ] T009 [US2] Tests of the story in `tests/gui/test_ai_song_flow_saved_edit.cpp`: records, sessions and provider calls unchanged

## Phase 5: User Story 3 - Edits survive a restart (P1)

**Goal**: The plan saved last is back. **Independent test**: `savedEditSurvivesARestart`

- [ ] T010 [US3] `openAiPlan` keeps, resumes or fills, in `src/gui/plan_editor_panel.cpp`; called from the `planReady` handler and the panel's factory in `src/gui/studio_shell.cpp` (FR-006)
- [ ] T011 [US3] Tests with a second window on the same song, two saved plans, and unreadable content, in `tests/gui/test_ai_song_flow_saved_edit.cpp`

## Phase 6: User Story 4 - The page says which plan is used (P2)

**Goal**: One line before the press. **Independent test**: `lineNamesThePlan`, `composeAgainKeepsTheEditor`

- [ ] T012 [US4] Label `aiSongReviewLine`, `reviewLine()` with the fields that the boxes decide, and the editor's change signal, in `src/gui/ai_song_flow.h`, `src/gui/ai_song_flow.cpp`, `src/gui/studio_shell.cpp` (FR-008, FR-009)
- [ ] T013 [US4] Tests of the line in every state in `tests/gui/test_ai_song_flow_saved_edit.cpp`

## Phase 7: Polish

- [ ] T014 The rule in `docs/guides/ai-composer.md`, step S1 (FR-012)
- [ ] T015 Build and run the tests of `quickstart.md`
- [ ] T016 Run the planted faults of `quickstart.md`; each turns its named case red
- [ ] T017 Generated lists (GUI inventory, reference pages) from the built program, as a separate last commit

## Dependencies

T002 before T004. T004 before T005 to T013. T015 before T016 and T017. MG-3986 is on main; MG-3988 and MG-3987 follow this feature.

## Parallel work

T003 and T014 touch no file of the other tasks.

## Strategy

US1 with US2 is the first useful step, because the stop belongs to the use. US3 and US4 follow.

## Phase 8: Convergence

- [ ] T018 Show with a test, or by hand and noted here, that an editor made again while a plan is in review shows that plan, in `tests/gui/test_ai_song_flow_saved_edit.cpp`, per Edge Cases (code in `src/gui/studio_shell.cpp`; test `editorMadeDuringReviewShowsThePlan`, written 2026-12-29, not run yet)

## Phase 9: Nothing else than what was approved (added 2026-12-29)

- [ ] T019 `studio song create --resume` uses the approved plan (FR-015): `src/cli/studio/studio_song.cpp`, block `approved-edited` in `tests/cli/studio/song/accept_plan_value_check.cpp`
- [ ] T020 The approval keeps the roles, and Start generation uses them (FR-013): `src/orchestration/llm_song_plan.cpp`, `src/gui/ai_song_flow.cpp`; tests `approvedRolesAreUsedAfterReopen` in `tests/gui/test_ai_song_flow.cpp` and US3 in `tests/core_standalone/llm_song_plan_check.cpp`
- [ ] T021 An approval without roles is asked about (FR-014): `src/gui/ai_song_flow.cpp`; test `approvalWithoutRolesIsAskedAbout`
- [ ] T022 Tests that an outside reader missed (2026-12-29): `onlyApprovedRolesAskTheAi` in `tests/gui/test_ai_song_flow.cpp` (FR-013 with a stand-in AI) and block
  `approved-roles` in `tests/cli/studio/song/accept_plan_value_check.cpp` (the warning of FR-015)
