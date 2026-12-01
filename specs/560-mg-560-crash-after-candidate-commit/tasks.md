# Tasks: MG-560 Crash after candidate commit

**Input**: specs/560-mg-560-crash-after-candidate-commit/ (spec, plan, research, data-model, contracts, quickstart)
**Tests**: requested (test-first; red log before the kill points exist). Reuses the MG-558 harness.

## Phase 1: Setup

- [X] T001 Register `fault_candidate_child` and `test_crash_after_candidate` in tests/fault_injection.cmake (MG_FAULT_DISPATCH_CHILD, MG_FAULT_CANDIDATE_CHILD, RUN_SERIAL, TIMEOUT 900)
- [X] T002 [P] Shared guided-session song tests/fault/fault_session_setup.h (mode song + locked Pad + locked note, plan approved, foundation done, bass@s01 running)
- [X] T003 [P] Research note docs/round3/research/mg-560-crash-after-candidate-commit.md

## Phase 2: User Story 1 - stored provider result survives (P1)

- [X] T004 [US1] Slots `receiptCommitted`, `receiptReturned` in tests/fault/test_crash_after_candidate.cpp (written first; red log .autonomy/evidence/MG-560/red.txt)
- [X] T005 [US1] Points `receipt-committed` (statement hook After the COMMIT of recordReceipt) and `receipt-returned` in tests/fault/fault_dispatch_child.cpp

## Phase 3: User Story 2 - stored role candidate survives (P1)

- [X] T006 [US2] Slots `roleCandidateEveryCommit` (dry run, kill before/after each COMMIT) and `roleCandidateReturned` (inbox after the task's next move, no request) in tests/fault/test_crash_after_candidate.cpp
- [X] T007 [US2] Helper tests/fault/fault_candidate_child.cpp (count | kill <tx> <before|after> | returned)

## Phase 4: User Story 3 - sensitivity (P2)

- [X] T008 [US3] Slot `sensitivity`: missing candidate (MG-559 receipt-in-transaction outcome), resend, duplicated role candidate reported

## Phase 4b: Findings

- [X] T011 F2: regression in tests/core_standalone/workspace_recovery_check.cpp (red .autonomy/evidence/MG-560/red-startup-recovery.log), fix in src/workspace/startup_recovery.cpp (plain request sessions are not loaded as orchestration sessions; a damaged orchestration policy is still reported) per FR-008
- [X] T012 F3: regression `checkEmptyDraftLeftByCrashIsReused` in tests/core_standalone/workspace_workbench_bridge_check.cpp (red .autonomy/evidence/MG-560/red-candidate-branch.log), fix in src/workspace/workbench_bridge.cpp saveCandidate (reuse an empty draft of the stem forked at the base) and the store-again check in `roleCandidateEveryCommit` per FR-009

## Phase 5: Polish

- [X] T009 Build Release, run `ctest -R "^test_crash_after_candidate$"` plus the MG-558/559 suites; logs and .autonomy/evidence/MG-560/evidence.log
- [X] T010 research_check and governance/docs checks

## Dependencies

Setup -> US1 -> US2 -> US3 -> Polish. MVP = US1.
