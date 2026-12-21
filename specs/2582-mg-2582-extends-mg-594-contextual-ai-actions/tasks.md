# Tasks: Steering and one selection-edits session (MG-2582)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/steering-and-session.md

## Phase 1: Foundational

- [ ] T001 Steering value, names, JSON, applySteering, measureSteering and steeringText in include/midigenesis/generators/steering.h and src/generators/steering.cpp (FR-001 to FR-004)

## Phase 2: User Story 1 - steering (P1)

- [ ] T002 [US1] RegenSpec::steering in include/midigenesis/generators/edit.h and src/generators/edit.cpp, applied before the last protection check (FR-002, FR-003)
- [ ] T003 [US1] Steering in the variant job record and work item: include/midigenesis/orchestration/variant_jobs.h, src/orchestration/variants/variant_jobs.cpp (FR-005)
- [ ] T004 [US1] Steering in the request, validation (`ctx.steering`), canonical record, payload and preview text: include/midigenesis/orchestration/contextual_actions.h, src/orchestration/contextual_actions.cpp (FR-004 to FR-006)
- [ ] T005 [US1] Density, register and contour lists in src/gui/context_action_dialog.h/.cpp and their rows in tools/repo_check/data/ux/capability-map.md (FR-001)
- [ ] T006 [US1] Slot steering in tests/gui/test_context_ai_actions.cpp, registered as backlog.r8_309.ac01 in tests/qt/CMakeLists.txt (SC-001, SC-002)

## Phase 3: User Story 2 - one session (P1)

- [ ] T007 [US2] SessionService::addTask in include/midigenesis/orchestration/session_service.h and src/orchestration/session_service.cpp (FR-007)
- [ ] T008 [US2] ContextActionService::create joins or starts the selection-edits session; contextActionSessions in src/orchestration/contextual_actions.cpp (FR-007, FR-008)
- [ ] T009 [US2] ComposerServices::latestOpenSession in src/gui/composer_tabs.cpp prefers other sessions (FR-009)
- [ ] T010 [US2] Slot oneSelectionEditsSession in tests/gui/test_context_ai_actions.cpp, registered as backlog.r8_309.ac02 (SC-003)

## Phase 4: User Story 3 - reasons and safety (P2)

- [ ] T011 [US3] Menu tooltips are shown in src/gui/context_ai_actions.cpp; the existing proof of AC-3 and AC-4 is cited in spec.md SC-004 (FR-010, FR-011)

## Phase 5: Polish

- [ ] T012 Build, run quickstart.md, the contextual, session, variant and regeneration tests and the governance checks

## Dependencies

T001 -> T002 -> T003 -> T004 -> T005 -> T006; T007 -> T008 -> T009 -> T010; T011 any time; T012 last. MVP: T001-T006.
