---
description: "Task list for MG-4169: a long workspace keeps every plan readable"
---

# Tasks: A long workspace keeps every plan readable (MG-4169)

**Input**: specs/4169-mg-4169-plan-history-of-its-own/ (spec.md, plan.md, research.md, data-model.md, contracts/plan-history.md, quickstart.md)

**Tests**: required by the spec (SC-001..SC-004, user's way and planted fault). No build or test run now (lead rule of
22 December); the combined build runs the quickstart later.

## Phase 1: Setup

- [X] T001 Confirm with git grep that `kMaxPlanEventsScanned` has no user outside src/orchestration/plan_editing.cpp and include/midigenesis/orchestration/plan_editing.h

## Phase 2: Foundational

- [X] T002 Add `MemoryWorkspaceStore::failSubjectReadsForTest()` in include/midigenesis/workspace/store.h and a `subjectReadsFailForTest` flag in `MemoryWorkspaceStore::State` in src/workspace/store.cpp; while set, `eventsFor` (reader and transaction, MG_MEMORY_SESSION_READ_METHODS) returns `ws.store.io` "simulated subject read failure (test hook)"; no product code calls it

## Phase 3: User Story 1 - Plans stay listed and editable in a long-lived song (P1)

**Goal**: the plan history is read from all records of the workspace's subject, oldest first.
**Independent Test**: test_mg4169_long_plan_history::longWorkspaceKeepsPlans.

- [X] T003 [US1] In src/orchestration/plan_editing.cpp `foldPlans`, replace `rd.events(kMaxPlanEventsScanned)` and the reverse walk by `rd.eventsFor(subject)` walked from the front, keeping the subject and kind filter
- [X] T004 [US1] Remove `kMaxPlanEventsScanned` from include/midigenesis/orchestration/plan_editing.h and name `orch.plan.history_unreadable` in the PlanEditor error comment
- [X] T005 [P] [US1] Add slot `longWorkspaceKeepsPlans` in tests/gui/test_mg4169_long_plan_history.cpp: plan A saved and rejected, plan B saved through the panel; 100,001 unrelated events appended in one transaction (half with the workspace subject and a non-plan kind, half without subject); a new panel lists A (rejected) and B; A opened, edited and saved gives revision 2; an alternative of B is created and started (one session) (planted fault: the old capped read lists nothing)
- [X] T006 [P] [US1] Add a core step in tests/core_standalone/plan_editing_check.cpp: the same 100,001-event case through PlanEditor (list, load, save, the rejection decision older than the window)

## Phase 4: User Story 2 - An unreadable history is named, never shortened (P1)

**Goal**: a read failure is `orch.plan.history_unreadable` with the store's reason; the panel shows it.
**Independent Test**: test_mg4169_long_plan_history::unreadableHistoryIsNamed.

- [X] T007 [US2] In src/orchestration/plan_editing.cpp `foldPlans`, return `orch.plan.history_unreadable` "the plan history of this workspace could not be read (<code>: <message>); no plan is listed until it can be read" when `eventsFor` fails
- [X] T008 [US2] In src/gui/plan_editor_panel.cpp `refreshPlans`, show a list error with `showResult(message, false)`; only "(new unsaved plan)" stays in the box
- [X] T009 [P] [US2] Add slot `unreadableHistoryIsNamed` in tests/gui/test_mg4169_long_plan_history.cpp: after `failSubjectReadsForTest()`, a new panel shows "Not done:" and "plan history" in its status and one row; Save refuses with the same text and the event count is unchanged (planted fault: refreshPlans silent on error)
- [X] T010 [P] [US2] Add a core step in tests/core_standalone/plan_editing_check.cpp: list, load and save return `orch.plan.history_unreadable` after the hook and store nothing

## Phase 5: User Story 3 - Small workspaces behave as today (P2)

**Goal**: same names, statuses, revision counts, head hashes and codes for small workspaces.
**Independent Test**: test_mg4169_long_plan_history::smallWorkspaceUnchanged and the unchanged core.plan_editing.

- [X] T011 [P] [US3] Add slot `smallWorkspaceUnchanged` in tests/gui/test_mg4169_long_plan_history.cpp: save, reject, save of a second plan; the panel lines, statuses, revision counts and head hashes equal those of `PlanEditor::list` and `load`

## Phase 6: Polish

- [X] T012 Write the converge table (FR, SC, AC to code line and assertion) in specs/4169-mg-4169-plan-history-of-its-own/tasks.md and leave the quickstart as the combined-build run

## Dependencies

- T002 before T009 and T010; T003 before T005 and T006; T007 before T009 and T010; T008 before T009.
- US1 and US2 touch the same function (foldPlans); do T003 and T007 together.

## Parallel Example

- T005, T006, T011 (different files or slots) after T003.

## Implementation Strategy

US1 is the MVP (the fault). US2 and US3 complete AC-2 and AC-3 in the same change.
