# Tasks: MG-561 Crash during approval

**Input**: specs/561-mg-561-crash-during-approval/ (spec, plan, research, data-model, contracts, quickstart)
**Tests**: requested (test-first; red log before the helper exists). Reuses the MG-558 harness and fault_session_setup.h.

## Phase 1: Setup

- [X] T001 Register `fault_approval_child` and `test_crash_during_approval` in tests/fault_injection.cmake (MG_FAULT_APPROVAL_CHILD, RUN_SERIAL, TIMEOUT 1800)
- [X] T002 [P] Research note docs/round3/research/mg-561-crash-during-approval.md (S910, S912, S913, reused S459)

## Phase 2: User Story 1 - all or nothing (P1)

- [X] T003 [US1] `initTestCase` (dry run) and `everyStatementOfTheApproval` in tests/fault/test_crash_during_approval.cpp with the whole-state oracle and the approve-again check (written first; red log .autonomy/evidence/MG-561/red.txt with a stub helper)
- [X] T004 [US1] Helper tests/fault/fault_approval_child.cpp (count | kill <tx> <stmt> <before|after> | ack)

## Phase 3: User Story 2 - no acknowledged loss (P1)

- [X] T005 [US2] `acknowledgedApprovalIsKept` and the monotonic rule in the sweep

## Phase 4: User Story 3 - sensitivity (P2)

- [X] T006 [US3] Slot `sensitivity`: half-applied state, lost approval (monotonic rule), duplicated version, changed lock reported

## Phase 4b: Findings

- [X] T008 F4 (open): classify half-applied outcomes, check the person's repeat completes them without a second version, report them per kill point, and keep "never half-applied" as a visible QEXPECT_FAIL in `everyStatementOfTheApproval`
- [X] T009 F4b (fixed): `halfUnrepairable == 0` required (red .autonomy/evidence/MG-561/red-f4b.txt: 6 kill points left an approval without its decision record); SessionService::transition gains optional same-transaction writes (include/midigenesis/orchestration/session_service.h, src/orchestration/session_service.cpp) and decideCandidate stores the task move and the decision record together (src/orchestration/guided_mode.cpp) per FR-009

## Phase 5: Polish

- [X] T007 Build Release, run `ctest -R "^test_crash_during_approval$"` plus the other fault suites and mode/inbox regressions; core-only build and tests; logs and .autonomy/evidence/MG-561/evidence.log; research_check

## Dependencies

Setup -> US1 -> US2 -> US3 -> Findings -> Polish. MVP = US1.

## Phase 6: Convergence

- [X] T010 Store the person's approval (candidate version, task move, decision record) in ONE workspace transaction, e.g. by letting the compare-and-commit path carry the session writes, then remove the QEXPECT_FAIL in tests/fault/test_crash_during_approval.cpp per FR-003 / SC-001 (contradicts; open finding F4, needs a lead/owner decision because it extends the shared workspace commit contract)

Resolution of T010 (lead decision 2026-12-01): red .autonomy/evidence/MG-561/red-f4.txt (52 half-applied kill points with the
QEXPECT_FAIL removed); ws::TransactionHook / ChangeRequest::alsoInTransaction (include/midigenesis/workspace/service.h,
src/workspace/service.cpp), DocumentBridge::commitEnvelope, acceptStoredCandidate, approveCandidate pass it through;
SessionService::transitionIn; decideCandidate writes the task move and the decision record inside the approval's commit.
