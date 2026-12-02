# Tasks: MG-595 AI activity view

**Input**: spec.md, plan.md, data-model.md, contracts/ai-activity.md, research.md, quickstart.md
**Tests**: required (constitution V, test-first with a red-phase log).

## Phase 1: Setup

- [X] T001 Register `core.ai_activity` in tests/round4_ai_flow.cmake
- [X] T002 [P] Declare the read model (ActivityLink, ActivityTask, ActivitySession, ActivityApproval, ActivityCost, ActivityAction, AiActivity, buildAiActivity) in include/midigenesis/orchestration/ai_activity.h with a stub src/orchestration/ai_activity.cpp returning `act.unimplemented`

## Phase 2: Foundational (tests first)

- [X] T003 Write tests/core_standalone/ai_activity_check.cpp (empty song idle; guided session with finished, running and held tasks; counts equal records; no percent or estimate words; inbox equality; known / unknown / uncertain ledger attempts; cancelled session not "now"; uncertain MG-594 action; every link kind; nothing written)
- [X] T004 Build and run against the stub; save .autonomy/evidence/MG-595/red-phase.log

## Phase 3: User Story 1 - See what the AI is doing now (P1)

- [X] T005 [US1] Implement sessions ("open = active, paused, interrupted"; finished = succeeded + cancelled; settled sessions counted, not listed), working-now tasks from MG-468 task cards with the MG-469 reason, MG-475 result counts, summary() and text() in src/orchestration/ai_activity.cpp
- [X] T006 [US1] Implement approvals from the MG-454 inbox with links (candidate for patches, else task or session)

## Phase 4: User Story 2 - Cost from the recorded ledger (P1)

- [X] T007 [US2] Implement the newest recorded budget period through the MG-463 view (totalsText; estimate label; open / uncertain / unknown counts)

## Phase 5: User Story 3 - Jump to the details (P2)

- [X] T008 [US3] Implement MG-594 actions needing attention (interrupted, uncertain) with action links; notes for unreadable records

## Phase 6: User Story 4 - Reachable without menus (P2)

- [X] T009 [P] [US4] Write tests/gui/test_ai_activity_view.cpp (offscreen: summary button text, one-step open of the dock from the status-bar button in a studio window, rows as text, Enter emits the link of each kind, no-workspace message, accessible names)
- [X] T010 [US4] Implement src/gui/ai_activity_view.{h,cpp} (AiActivityView, AiActivityButton, installAiActivity with dock `dockAiActivity`, permanent status-bar button, 5-second read-only refresh, detail routing)
- [X] T011 [US4] Install from src/gui/mainwindow.cpp with one call

## Phase 7: Polish

- [X] T012 [P] Research note docs/round4/research/ai-activity-view.md (S1062..S1065, already registered); `python -I scripts/research_check.py`
- [X] T013 Capability rows (docs/round3/ux/capability-map.md) and regenerated UX inventory for the new controls
- [X] T014 Release and core Release builds (-j 6); targeted tests plus the UX, studio and reused read-model suites; logs under .autonomy/evidence/MG-595/
- [X] T015 Evidence README .autonomy/evidence/MG-595/README.md

## Dependencies

T001-T002 -> T003-T004 -> US1 -> US2, US3 -> US4 -> Polish. T009 and T012 may run in parallel with US2/US3.

## Implementation strategy

MVP = US1 (sessions, now, approvals). Then cost, actions, the Qt view and its placement.

## Phase 8: Convergence

- [X] T016 Record in docs/round4/research/ai-activity-view.md and .autonomy/evidence/MG-595/README.md that the classic studio hosts the view in a tool window (`aiActivityWindow`) while the Studio 2.0 shell uses the dock, as the interim placement until MG-584 decides per FR-008 (partial)
