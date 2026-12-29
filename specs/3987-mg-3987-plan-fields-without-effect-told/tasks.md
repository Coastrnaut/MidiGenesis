# Tasks: Changes in the Plan editor that this song will not use are named

**Input**: Design documents from `/specs/3987-mg-3987-plan-fields-without-effect-told/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/unused-fields.md; MG-3985, MG-3986 and MG-3988 on the same branch

**Tests**: requested (each acceptance point has a test and a planted fault)

A task is ticked only from a build or test log.

## Phase 1: Setup

- [ ] T001 Register `ai.plan_edit_field_table` in `tests/composer_review.cmake` and `gui.plan_edit_unused_fields` in `tests/qt/CMakeLists.txt`

## Phase 2: Foundational

- [ ] T002 Add `planFieldsWithoutEffect()` and `changedWithoutEffect(from, now)` to `include/midigenesis/composer/ai_song_flow.h` and `src/composer/ai_song_flow.cpp`: the keys of data-model.md in the order of the form, compared in the stored form (FR-001, FR-003)

## Phase 3: User Story 1 - A change without effect is told before the press (P1)

**Goal**: the page names each changed field without effect before Approve.

**Independent test**: `test_plan_edit_unused_fields`, cases `eachFieldIsNamed` and `approvalGoesOn`.

- [ ] T003 [US1] Write `eachFieldIsNamed` (six fields, eight boxes, several at once, put back) and `approvalGoesOn` (no question, the fields stored as typed) in `tests/gui/test_plan_edit_unused_fields.cpp`
- [ ] T004 [US1] Keep the measure with its attempt id in `src/gui/plan_editor_panel.h` and `src/gui/plan_editor_panel.cpp`: filled, read and put back in `openAiPlan` and `openAiDraft` (FR-003)
- [ ] T005 [US1] Make the sentence of contracts/unused-fields.md in `reviewFor` and hand it over as `ReviewedPlan::unused` in `src/gui/plan_editor_panel.cpp` (FR-002, FR-005)
- [ ] T006 [US1] Show it as label `aiSongUnusedLine` under the review line in `src/gui/ai_song_flow.h` and `src/gui/ai_song_flow.cpp`, refreshed with it (FR-006, FR-008)

## Phase 4: User Story 2 - No false alarm (P1)

**Goal**: untouched plans and acting fields show no sentence.

**Independent test**: case `untouchedAndActingFieldsAreQuiet` and `anotherPlanIsQuiet`.

- [ ] T007 [US2] Write `untouchedAndActingFieldsAreQuiet` (a stored plan with 24 layers and "bass, fretless"; name, key, tempo, metre, section name, bars, order) and `anotherPlanIsQuiet` in `tests/gui/test_plan_edit_unused_fields.cpp` (FR-003, FR-007)

## Phase 5: User Story 3 - The same after a restart (P2)

**Goal**: saving hides nothing.

**Independent test**: case `sameAfterSaveAndRestart`.

- [ ] T008 [US3] Write `sameAfterSaveAndRestart` (after Save, in a new window, opened from the list) in `tests/gui/test_plan_edit_unused_fields.cpp` (FR-004)

## Phase 6: User Story 4 - A new field can't be forgotten (P2)

**Goal**: a stored field in neither group turns a check red.

**Independent test**: `ai.plan_edit_field_table`.

- [ ] T009 [P] [US4] Write `tests/core_standalone/plan_field_table_check.cpp`: walk the keys of `planDraftToJson` of a draft without default values, change one at a time, compare `generationPlanText` (FR-009)

## Phase 7: Polish

- [ ] T010 [P] Say in `docs/guides/ai-composer.md`, step S1, which fields act and what to do for the others (FR-010)
- [ ] T011 Write the planted faults of quickstart.md as patches outside the repository, and check that each applies
- [ ] T012 Build `mg_core_tests` and `mg_studio_tests` and run the tests of quickstart.md
- [ ] T013 Run each planted fault and record the test that it turns red
- [ ] T014 Regenerate the lists of controls and texts from the built program in a commit of their own (`tests/resources/generated`)

## Dependencies & Execution Order

T001 and T002 first; T003 to T006 before T007 and T008; T009 needs T002 only. T012 to T014 need a build slot.

## Parallel Example

T009 and T010 can run beside T004 to T006 (other files).

## Implementation Strategy

US1 with US2 is the smallest useful part: without US2 the sentence would alarm wrongly. US3 needs no further code beyond T004. US4 guards the list.
