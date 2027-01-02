# Tasks: A tempo, metre or key typed in the Plan editor is used

**Input**: Design documents from `/specs/3988-mg-3988-plan-edit-third-value-kept/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/

**Tests**: Requested by the spec: each acceptance point has a test and a planted fault.

A box is ticked only from a build or test log.

## Phase 1: Setup

- [x] T001 Register `orch.plan_third_value` in `tests/composer_review.cmake` and `gui.plan_edit_third_value` in `tests/qt/CMakeLists.txt`

## Phase 2: Foundational

- [x] T002 The rule for all three outcomes in `applyPlanValueDecisions`, keys compared as keys in `usesPlanValue`, and `PlanValueDecision::value` ("written only for `editor_value`"; "a missing `value` is empty") in `include/midigenesis/orchestration/llm_song_plan.h` and `src/orchestration/llm_song_plan.cpp` (FR-001, FR-002, FR-003, FR-009)
- [x] T003 Core check in `tests/core_standalone/plan_third_value_check.cpp`: every cell of the outcome table for three fields, key spellings, applied twice, old and new entries read and written, adoption record (FR-001 to FR-003, FR-009, FR-010)

## Phase 3: User Story 1 - A typed third value is used (P1)

**Goal**: The typed value is in the plan, the song and the record. **Independent test**: `typedValueIsUsed`, `unreadableKeyStops`

- [x] T004 [US1] `approvePlan` uses the shared rule without the reset loop, and the status names a typed value, in `src/gui/ai_song_flow.cpp` (FR-001, FR-004, FR-008)
- [x] T005 [US1] Tests of the story in `tests/gui/test_plan_edit_third_value.cpp`, through the window with a scripted provider (SC-001, SC-003)

## Phase 4: User Story 2 - The box follows what the person types (P1)

**Goal**: Editor, box and song agree. **Independent test**: `boxFollowsTyping`, `keysAreComparedAsKeys`, `fillingMovesNoBox`, `savedPlanValueSurvivesARestart`

- [x] T006 [US2] Signals `valueEdited(field)` and `planOpened()` in `src/gui/plan_editor_panel.h` and `src/gui/plan_editor_panel.cpp` (FR-005, FR-006)
- [x] T007 [US2] `planValueEdited(field)` and `takeEditorValues()` in `src/gui/ai_song_flow.h` and `src/gui/ai_song_flow.cpp`, connected in `src/gui/studio_shell.cpp` (FR-005, FR-006)
- [x] T008 [US2] Object name `planValueChoice_key` in `src/gui/ai_song_flow.cpp` (FR-011)
- [x] T009 [US2] Tests of the story in `tests/gui/test_plan_edit_third_value.cpp`

## Phase 5: User Story 3 - The line names each value before approval (P2)

**Goal**: The value is told before the press. **Independent test**: `lineNamesEachValue`

- [x] T010 [US3] `reviewLine()` made from the decisions, refreshed by a click on a box, in `src/gui/ai_song_flow.cpp`; the test of MG-3985's sentence in `tests/gui/test_ai_song_flow_saved_edit.cpp` reads the new text (FR-007)
- [x] T011 [US3] Tests of the story in `tests/gui/test_plan_edit_third_value.cpp` (SC-002)

## Phase 6: User Story 4 - The command line follows the same rule (P3)

**Goal**: One rule. **Independent test**: `core.studio_song_accept_plan_value` unchanged, `orch.plan_third_value`

- [x] T012 [US4] Run `tests/cli/studio/song/accept_plan_value_check.cpp` unchanged (FR-010, SC-004)

## Phase 7: Polish

- [x] T013 The rule for the three fields in `docs/guides/ai-composer.md`, step S1 (FR-012)
- [x] T014 Run the planted faults of quickstart.md; each turns its test red (decision 494: none of the five areas, so no planted fault run is claimed)
- [x] T015 Regenerate the lists that name window objects from the built program, in a last commit of its own (done for the whole candidate in e3c007114f, after this feature's code cbb37b9df3, and again in d30f157580; no list names the three boxes)

## Dependencies

T002 before T004, T007 and T010; T006 before T007. US2 and US3 need US1. All need MG-3985 and MG-3986.

## Parallel example

T003 beside T006 and T008; T013 beside every code task.

## Implementation strategy

The core rule and User Story 1 end the silent loss. The box and the line follow in the same part, because without them the page would show a box that doesn't decide.
