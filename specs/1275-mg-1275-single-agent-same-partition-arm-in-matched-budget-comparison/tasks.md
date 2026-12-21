# Tasks: single-agent arm on the same partition and budget (MG-1275)

## Phase 1: Setup

- [ ] T001 Declare `ArmLimits`, `planMatchedArms`, `checkMatchedArms` in include/midigenesis/orchestration/matched_budget_arms.h

## Phase 2: User Story 1 - plan both arms (P1)

- [ ] T002 [US1] Implement `planMatchedArms` (input refusals, tool lists from roleToolNames, both arms, offline fields) in src/orchestration/matched_budget_arms.cpp

## Phase 3: User Story 2 - mismatched arms refused (P1)

- [ ] T003 [US2] Implement `checkMatchedArms` with the codes partition_differs, tools_differ, budget_differs, agents, not_offline, bad_plan
- [ ] T004 [US2] Check program tests/core_standalone/matched_budget_arms_check.cpp registered as core.matched_budget_arms in tests/ai_song_flow.cmake: equal arms, one agent, five planted mismatches, bad input, one-role partition

## Phase 4: Polish

- [ ] T005 Targeted tests and results recorded
