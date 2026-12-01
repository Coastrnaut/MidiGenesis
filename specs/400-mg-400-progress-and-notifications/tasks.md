# Tasks: MG-400 Progress and notifications

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/notifications-contract.md, quickstart.md
**Tests**: required (constitution V). Red phase recorded in `.autonomy/evidence/MG-400/`.

## Phase 1: Setup

- [X] T001 Register `shell_notifications_check` (core.shell_notifications) and mark `test_notifications` RUN_SERIAL in tests/shell.cmake

## Phase 2: Foundational (tests first)

- [X] T002 [P] Write tests/core_standalone/shell_notifications_check.cpp per contracts/notifications-contract.md and data-model.md ("at most 200", "unresolved sticky errors are never dropped", coalescing, banner rule, job counts vs an oracle over random state sequences, saveFailedNotice MG-313 fields, jobNotice severities)
- [X] T003 [P] Write tests/gui/test_notifications.cpp (studio2: routine sequence of 6 operations opens 0 modal windows and yields the expected notices; save failure sticky banner with Retry save resolves after retry; one notice per finished job; job summary equals JobManager states; keyboard and spoken names; classic unchanged)
- [X] T004 Build and record the red phase in .autonomy/evidence/MG-400/red-phase-build.log

## Phase 3: User Story 1 - Routine work never interrupts (P1)

- [X] T005 [US1] NotificationCenter, Notice, coalescing and bound in include/midigenesis/shell/notifications.h and src/shell/notifications.cpp
- [X] T006 [US1] NotificationHub, NotificationsPanel (dockNotifications) and status-bar capture in src/gui/notification_area.{h,cpp}; dock, catalog entry and actionShowNotifications in src/gui/studio_shell.cpp and src/shell/layout.cpp

## Phase 4: User Story 2 - Actionable errors (P1)

- [X] T007 [US2] saveFailedNotice/jobNotice in src/shell/notifications.cpp; NotificationBanner under the project header with actions, Dismiss, Details and the accessible Alert event in src/gui/notification_area.cpp

## Phase 5: User Story 3 - Job summary (P2)

- [X] T008 [US3] JobCounts/countJobs/jobSummaryText in src/shell/notifications.cpp; JobManager::states() and jobStarted signal in src/gui/panels.{h,cpp}; summary label and Open Jobs in the panel

## Phase 6: Polish

- [X] T009 [P] Research note docs/round3/research/notifications.md; source S724 in the source register and research review
- [X] T010 [P] keyboard.md (actionShowNotifications), capability-map.md rows, UX inventory regeneration
- [X] T011 Release build, targeted ctest, Qt-free core build and checks; logs in .autonomy/evidence/MG-400/
- [X] T012 Evidence README and scoped commit

## Dependencies

T001 -> (T002, T003) -> T004 -> US1 -> US2 -> US3 -> Polish.

## Implementation strategy

MVP = US1 + US2 (acceptance: no modal spam; error details accessible).

## Phase 7: Convergence

- [X] T013 Add a Details button to the notification banner that opens View > Panels > Notifications with the notice selected (src/gui/notification_area.cpp) and test it in tests/gui/test_notifications.cpp per FR-004 and plan (partial)
