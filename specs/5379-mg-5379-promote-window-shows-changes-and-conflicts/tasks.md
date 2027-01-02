# Tasks: Promote candidate shows the changes and conflicts before the choice (MG-5379)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/promotion-words.md](contracts/promotion-words.md), [quickstart.md](quickstart.md)

**Tests**: required, written before the code. [red: ...] says without what a test must fail. No new project or package, so there is no setup phase.
A box is ticked from a build or test log, by its path.

## Phase 1: Foundational

- [ ] T001 Test `backlog.mg_5379.words` in tests/core_standalone/promotion_view_check.cpp: songs with changed notes, five pairs of changes, conflicts not checked; each text by hand [red: without the function]
- [ ] T005 `promotionWords` in src/workspace/promotion_words.cpp; `mergeReasonText` public in src/workspace/merge_conflicts.cpp

## Phase 2: User Story 1 - read the change before choosing (P1)

**Independent test**: the four tests of T002 and T011

- [ ] T002 [US1] Tests `backlog.mg_5379.list_before_the_choice`, `conflicts_are_those_of_staging`, `unchecked_conflicts_are_said` in tests/gui/test_mg5379_promote_window.cpp [red: today's window]
- [ ] T011 [US1] A draft of several versions: `previewWholeDraft` in src/workspace/promotion_view.cpp; tests `backlog.mg_5379.whole_draft_is_listed` and `backlog.mg_5379.words` [red: compared with the first parent]
- [ ] T006 [US1] `PromoteDialog` and `promotionList` in src/gui/promote_dialog.cpp; Cancel is the default button (US2)

## Phase 3: User Story 2 - nothing happens by accident (P1)

**Independent test**: the two tests of T003

- [ ] T003 [US2] Tests `backlog.mg_5379.enter_and_esc_choose_nothing`, `long_list_by_keyboard` in tests/gui/test_mg5379_promote_window.cpp [red: today's window]

## Phase 4: User Story 3 - the branch moves on (P1)

**Independent test**: `backlog.mg_5379.branch_moves_on`

- [ ] T004 [US3] Test `backlog.mg_5379.branch_moves_on` in tests/gui/test_mg5379_promote_window.cpp [red: today's window]
- [ ] T007 [US3] `promoteCandidateInteractive` in src/gui/mainwindow.cpp: the window in place of the list of two ways; the list "made anew when the preparation was made on another version"

## Phase 5: Polish

- [ ] T012 [US1] Test `backlog.mg_5379.incomplete_list_is_said`, then `mayBeIncomplete` in src/workspace/promotion_view.cpp and its sentence
- [ ] T013 [US3] Test `backlog.mg_5379.own_edits_are_said`, then the two sentences for the person's own unsaved edits in src/gui/mainwindow.cpp
- [ ] T008 The tests of MG-5350 press the new button (tests/gui/test_mg5350_changed_branch.cpp); all of them and `test_studio_promotion` run again
- [ ] T009 docs/guides/professional.md
- [ ] T010 The planted faults of SC-004 as patches, not run without the owner's approval

## Dependencies

Tests T001 to T004 first (red), then T005 -> T011 -> T006 -> T007 -> T008. T009 can be written beside the code. MVP: US1 with the default button of US2.
