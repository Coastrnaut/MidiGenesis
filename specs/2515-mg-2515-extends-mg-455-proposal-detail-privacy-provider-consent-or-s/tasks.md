# Tasks: MG-2515 Show and announce a changed role model before sending

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/role-model-change.md

## Phase 1: Setup

- [X] T001 Declare `ModelSide`, `RoleModelChange`, `roleModelChange`, `revisionSendPreviewText` and `announceRoleModelChanges` in include/midigenesis/orchestration/role_model_change.h per contracts/role-model-change.md

## Phase 2: Foundational

- [X] T002 Implement `roleModelChange` (exact compare of profile, model and mock; side wording "<profile> (<model>)", "no model recorded" for an empty model, ", scripted mock" for mock) in src/orchestration/role_model_change.cpp

## Phase 3: User Story 1 - changed model in the send preview (P1)

- [X] T003 [US1] Implement `revisionSendPreviewText` (offline route: "Offline revision: nothing is sent."; provider route: change line first, then size, profile, model, role, hash and scope) in src/orchestration/role_model_change.cpp

## Phase 4: User Story 2 - announcement before send (P2)

- [X] T004 [US2] Implement `announceRoleModelChanges` (caller's role order; latest proposal by createdAt then candidate hash; no proposal: no line; offline configuration: "nothing will be sent for it") in src/orchestration/role_model_change.cpp

## Phase 5: Tests and registration

- [X] T005 Write tests/core_standalone/r8_242_role_model_change_check.cpp with modes ac01 (US1 scenarios 1-5, planted reverted preview) and ac02 (US2 scenarios 1-3, offline edge, planted empty announcement); no request text in any line
- [X] T006 Register `backlog.r8_242.ac01` and `backlog.r8_242.ac02` in tests/privacy_provider_r7.cmake and add sorted rows to tests/governance/gate_core_step/core-step-dropped-tests.tsv
- [X] T007 Re-configure, build mg_core_tests through the token and run `^backlog\.r8_242\.ac0[12]$`

## Dependencies

T001 -> T002 -> T003, T004 (same file, in order) -> T005 -> T006 -> T007. MVP: US1.

## Phase 6: Convergence

- [X] T008 Replace the ac02 planted fault in tests/core_standalone/r8_242_role_model_change_check.cpp with a planted announcer (MG-455 behaviour: no lines) checked by the same US2/AC1 assertions, which must fail, per FR-005 (partial)
