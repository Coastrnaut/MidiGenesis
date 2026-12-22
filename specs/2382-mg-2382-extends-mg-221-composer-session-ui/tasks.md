# Tasks: MG-2382 Extends MG-221 Composer session UI

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/tests.md

## Phase 1: Setup

- [ ] T001 Create the test skeleton tests/gui/test_composer_session_ext.cpp (MG_QTEST_MAIN, MG-221 fixture plan, offscreen)

## Phase 2: Foundational

- [ ] T002 Add the Qt-free comparison header include/midigenesis/orchestration/tool_arm_compare.h (ToolArmComparison per data-model.md: begin, end, barText, added/removed per arm, identical, differences "up to 20 lines, then and N more", stagedNothing, report)
- [ ] T003 Implement compareToolArms in src/orchestration/tool_arm_compare.cpp (union range of ws::changedRange, sorted note tuples track/pitch/start/duration/velocity, verdict text verbatim from spec Story 1)

## Phase 3: User Story 1 - Tools on versus off (P1)

- [ ] T004 [US1] Slot toolArmsCompared in tests/gui/test_composer_session_ext.cpp: two offline panel runs (useTools true/false), approve the first Staged row, compare; identical yes with range and verdict; planted one-note edit gives identical no with the event listed; song untouched by the comparison
- [ ] T005 [US1] Slot toolArmsComparedPlanted: MG-221's report (tool calls/log only) fails the verdict oracle

## Phase 4: User Story 3 - Pending after cancel (P1)

- [ ] T006 [US3] Slot pendingAfterCancel: after staging, cancel; statuses kept, document unchanged, run log gains no role, status text verbatim; then approve one staged row = one undo step
- [ ] T007 [US3] Slot pendingAfterCancelPlanted: a cancel that rejects every staged row fails the pending oracle

## Phase 5: User Story 2 - Staged-plan contracts (P2)

- [ ] T008 [US2] Slot stagedPlanContracts: status text, proposals table rows with role and status, plan label names roles, run log names each role, document unchanged, nothing to undo - all six together
- [ ] T009 [US2] Slot stagedPlanContractsPlanted: each contract planted wrong in a copy of the observed values is named

## Phase 6: Polish

- [ ] T010 Register test_composer_session_ext and backlog.r8_109.{ac01,ac01_planted,ac02,ac02_planted,ac03,ac03_planted} in tests/qt/CMakeLists.txt (offscreen, TIMEOUT 600, RESOURCE_LOCK qt-offscreen)
- [ ] T011 Build mg_studio_tests and run ctest "^(backlog\.r8_109\.|test_composer_session)" plus governance.(interface_index|r6_test_honesty)

## Dependencies

T001-T003 first; US1, US3, US2 slots are independent of each other; T010-T011 last. MVP: US1.
