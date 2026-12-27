# Tasks: A paid plan of Compose is kept before it is used (MG-4802)

**Input**: Design documents from `/specs/4802-mg-4802-paid-plan-kept/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/kept-plans.md, quickstart.md

**Tests**: requested (SC-004: each with a planted fault)

## Phase 1: Setup

- [ ] T001 Confirm the four ways of losing the plan and the merge distance to MG-4441 (research R1, R4) in src/gui/mainwindow.cpp. Merge distance, measured on 2026-12-27: MG-4441 is on feat/mg-4434-close-keeps-the-song (0b9648ae67) and not in this branch. The common commit is 16b7b6c742; that branch is 36 commits ahead of it. A merge conflicts in 8 files, among them src/gui/mainwindow.cpp in 10 places: both ways of Compose take the new stop of MG-4441 beside `received` of this feature.

## Phase 2: Foundational

- [x] T002 `StructuredOptions::received`, called in `requestStructured` directly after `provider.send`; false stops the repair request, in include/midigenesis/ai/structured.h and src/ai/provider/structured.cpp
- [x] T003 `planFromKeptText`: the checks of a new answer for a stored text, in include/midigenesis/ai/structured.h and src/ai/provider/structured.cpp
- [x] T004 [P] `planKeptNotice` in include/midigenesis/shell/notifications.h and src/shell/notifications.cpp
- [x] T005 Files (`call-<ms>.txt`, `used-call-<ms>.txt`), the probe and the per-job collector `PlanAnswers` in src/gui/kept_plans.h and src/gui/kept_plans.cpp
- [x] T006 `JobContext::received` in src/gui/panels.h, filled by `startComposeJob` in src/gui/mainwindow.cpp

## Phase 3: User Story 1 - The paid plan survives (P1)

**Goal**: every answer is on disk before it is used. **Independent test**: `backlog.mg_4802.kept_before_the_check`

- [x] T007 [US1] `composeWithProvider` probes the folder before the consent question and hands `ctx.received` to the plan request, src/gui/mainwindow.cpp
- [x] T008 [US1] End of a job: one notice, or the status line in the classic window, when the plan's song is not in place, src/gui/mainwindow.cpp
- [x] T009 [US1] At the start of a window: the notice for unused plans, src/gui/mainwindow.cpp
- [x] T010 [US1] Tests kept_before_the_check, late_cancel_keeps_the_plan, killed_studio_names_the_plan, failed_compose_keeps_the_plan, unwritable_folder_sends_nothing, denied_answer_not_on_disk in tests/gui/test_mg4802_paid_plan_kept.cpp; the hook alone, and the same requests with and without it (FR-009), in tests/unit/test_structured.cpp

## Phase 4: User Story 2 - The person gets at the plan (P1)

**Goal**: read it and make the song. **Independent test**: `backlog.mg_4802.late_cancel_keeps_the_plan`

- [x] T011 [US2] `KeptPlansWindow` (list, answer box, make the song) in src/gui/kept_plans.cpp
- [x] T012 [US2] `composeFromKeptPlan` without a request, and one shared step from plan to song, src/gui/mainwindow.cpp
- [x] T013 [US2] `showKeptPlans` in src/gui/notification_area.cpp; Generate > "Kept AI plans..." in src/gui/mainwindow.cpp, src/shell/levels.cpp, src/shell/palette.cpp and resources/ux/ia-catalogue.json
- [x] T014 [US2] Test lock_in_the_classic_window and the window steps in tests/gui/test_mg4802_paid_plan_kept.cpp

## Phase 5: User Story 3 - A Compose that works stays quiet (P2)

**Goal**: nothing extra after a success. **Independent test**: `backlog.mg_4802.success_is_quiet`

- [x] T015 [US3] Mark the job's plans as used in `placeComposedSong`, only for a song of the AI's plan, src/gui/mainwindow.cpp
- [x] T016 [US3] Test success_is_quiet in tests/gui/test_mg4802_paid_plan_kept.cpp

## Phase 6: Polish

- [x] T017 Register the tests in tests/qt/CMakeLists.txt
- [ ] T018 Say in docs/guides where kept plans lie and how to delete them
- [x] T021 Closing asks about each answer that is only in the window (FR-013): `KeptPlansWindow::mayClose`, `MainWindow::mayLosePlans` in src/gui/kept_plans.cpp and src/gui/mainwindow.cpp; test closing_asks_about_the_answer
- [x] T022 The notice and the classic status line name where every answer is, also an earlier one, in src/shell/notifications.cpp and src/gui/mainwindow.cpp; tests write_fails_later, earlier_answer_stays_named
- [x] T023 List an unreadable file with the reason, in src/gui/kept_plans.cpp; test unreadable_file_is_listed
- [x] T024 Hold that Compose with a compatible model elsewhere is refused before a request; test compatible_elsewhere_sends_nothing
- [x] T019 Build; run `^backlog\.mg_4802\.`, test_mg4051_compose_fallback_announced, test_mg4280_compose_limits, test_structured and the area tests
- [ ] T020 Planted faults of quickstart.md, each red, then restored

## Dependencies

T001 → T002, T003, T005 → T006 → T007 → T008, T009 → T010. US2 needs T005 and T008. US3 needs T008. T017 to T020 last.

Parallel: T004 beside T002; the guide (T018) beside the tests.

## Implementation Strategy

US1 alone already keeps the text on disk; US2 makes it reachable; US3 removes the noise. They join together.
