# Tasks: Promote candidate shows the changes and conflicts before the choice (MG-5379)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/promotion-words.md](contracts/promotion-words.md)

- [ ] T001 Test `backlog.mg_5379.words`: three songs with changed notes, five pairs of changes, conflicts not checked; each text by hand [red: without the function]
- [ ] T002 [US1] Tests `backlog.mg_5379.list_before_the_choice`, `conflicts_are_those_of_staging`, `unchecked_conflicts_are_said` [red: today's window]
- [ ] T003 [US2] Tests `backlog.mg_5379.enter_and_esc_choose_nothing`, `long_list_by_keyboard` [red: today's window]
- [ ] T004 [US3] Test `backlog.mg_5379.branch_moves_on` [red: today's window]
- [ ] T011 [US1] A draft of several versions: `previewWholeDraft` in src/workspace/promotion_view.cpp; tests `backlog.mg_5379.whole_draft_is_listed` and `backlog.mg_5379.words` [red: compared with the first parent]
- [ ] T005 `promotionWords` in src/workspace/promotion_words.cpp; `mergeReasonText` public
- [ ] T006 [US1] [US2] `PromoteDialog` and `promotionList` in src/gui/promote_dialog.cpp
- [ ] T007 [US3] `promoteCandidateInteractive`: the window in place of the list of two ways; the list made again for a newer version
- [ ] T008 The tests of MG-5350 press the new button; all of them and `test_studio_promotion` run again
- [ ] T009 docs/guides/professional.md
- [ ] T010 The planted faults of SC-004 as patches, not run
