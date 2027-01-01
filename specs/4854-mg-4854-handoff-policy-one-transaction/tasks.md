# Tasks: A handoff and a run policy change are stored whole or not at all (MG-4854)

**Input**: Design documents from `specs/4854-mg-4854-handoff-policy-one-transaction/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/one-transaction.md, quickstart.md

**Tests**: asked for by the spec. A task is ticked only from a build or test log.

## Phase 1: Setup

No task: no new file, target or dependency.

## Phase 2: Foundational

- [ ] T001 `commitDecision` in include/midigenesis/orchestration/session_service.h and src/orchestration/session_service.cpp: a commit that reports a failure is read back (FR-004)

## Phase 3: User Story 1 - A handoff that fails changes nothing (P1)

**Goal**: every moved task and the approval in one transaction. **Independent Test**: `core.provider_handoff`, `test_provider_handoff_dialog`.

- [ ] T002 [US1] Core cases "all or nothing" and "a task changed in between" in tests/core_standalone/provider_handoff_check.cpp (scenarios 1, 2, 4, 5; edge cases; FR-007)
- [ ] T003 [P] [US1] `failedHandoffChangesNothing` in tests/gui/test_provider_handoff_dialog.cpp, with a real song file opened again (scenarios 1 to 3; FR-003, FR-005)
- [ ] T004 [US1] `AssignmentService::reassignIn` in include/midigenesis/orchestration/task_assignment.h and src/orchestration/tasks/task_assignment.cpp
- [ ] T005 [US1] `ResumeRouter::prepareSwitch` in include/midigenesis/orchestration/resume_routing.h and src/orchestration/resume_routing.cpp
- [ ] T006 [US1] `applyHandoff` in src/orchestration/provider_handoff.cpp: prepare every move, then one transaction (FR-001, FR-005)
- [ ] T007 [US1] `ProviderHandoffDialog::handOff` in src/gui/provider_handoff_dialog.cpp: refresh first, then the reason (FR-003)

## Phase 4: User Story 2 - A policy change that fails changes nothing (P1)

**Goal**: mode, milestones and policy in one transaction. **Independent Test**: `core.run_policy`, `test_run_policy_panel`.

- [ ] T008 [US2] Core case "all or nothing" and the changed expectation of "milestone refusal keeps the mode" in tests/core_standalone/run_policy_check.cpp (scenarios 1, 2, 4, 5)
- [ ] T009 [P] [US2] `failedChangeChangesNothing` and `reasonStaysAfterTheRefresh` in tests/gui/test_run_policy_panel.cpp, with a real song file opened again (scenarios 1 to 3)
- [ ] T010 [US2] `SessionService::setModeIn` in include/midigenesis/orchestration/session_service.h and src/orchestration/session_service.cpp
- [ ] T011 [US2] `CollaborativeMode::defineMilestonesIn` in include/midigenesis/orchestration/collaborative_mode.h and src/orchestration/collaborative_mode.cpp
- [ ] T012 [US2] `RunPolicyService::apply` in src/orchestration/run_policy.cpp: one transaction (FR-002)
- [ ] T013 [US2] `RunPolicyPanel::apply` in src/gui/run_policy_panel.cpp: refresh first, then the reason (FR-003)

## Phase 5: Polish

- [ ] T014 Each plant (kept outside the repository) turns its test red, and the tests of quickstart.md are green without it
- [ ] T015 The tests that use the changed entry points stay green: `core.*handoff*`, `core.resume_routing*`, `core.*mode*`, `core.approval_inbox*`, `cli.r8_245_handoff_show`, `test_composer_journey` (FR-006)

## Dependencies

T001 before T006 and T012; T004 and T005 before T006; T010 and T011 before T012. The two stories don't depend on each other.

## Parallel Example

T003 and T009 are in different files and can be written at the same time.

## Implementation Strategy

User Story 1 alone is a complete part; User Story 2 follows with the same way of sharing a transaction.
