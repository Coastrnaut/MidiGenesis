# Tasks: No says what was saved (MG-4931)

**Input**: [spec.md](spec.md), [plan.md](plan.md), [contracts/question-texts.md](contracts/question-texts.md)

A task is ticked only from a build or test log. Nothing is built on this branch before the shared build.

## Phase 1: User Story 1 - the person knows what No does (P1)

**Independent test**: `test_mg4737_promotion_window`

- [ ] T001 [US1] Cases `noKeepsTheSavedEdit` and `noWithoutWaitingEdits` in `tests/gui/test_mg4737_promotion_window.cpp`, each for Run controls and the A/B panel
- [ ] T002 [US1] The two sentences in `src/gui/promotion_notice.h` and `src/gui/promotion_notice.cpp`
- [ ] T003 [US1] Run controls in `src/gui/session_controls_bar.h`, `src/gui/session_controls_bar.cpp` and `src/gui/studio_shell.cpp`
- [ ] T004 [US1] The A/B panel in `src/gui/compare_dock.cpp`
- [ ] T007 [US1] Case `refusalAfterTheSaveSaysWhatStays` in `tests/gui/test_mg4737_promotion_window.cpp`, for both places, with and without a waiting edit; the sentence in `src/gui/session_controls_bar.cpp`
- [ ] T008 [US1] "Use variant" in `src/gui/panels.cpp`; the texts in `tests/gui/test_candidate_flow_gui.cpp`, `useVariantKeepsOneCandidate`

## Phase 2: Polish

- [ ] T005 The planted fault (today's texts; a patch outside the repository) turns `noKeepsTheSavedEdit`, `refusalAfterTheSaveSaysWhatStays` and `useVariantKeepsOneCandidate` red; taken back, green
- [ ] T006 Run the A/B, promotion and session suites

## Dependencies

T002 before T003 and T004.

## Implementation strategy

One story, one change.
