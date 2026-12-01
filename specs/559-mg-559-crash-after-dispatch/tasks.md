# Tasks: MG-559 Crash after dispatch

**Input**: specs/559-mg-559-crash-after-dispatch/ (spec, plan, research, data-model, contracts/kill-points.md, quickstart)
**Tests**: requested (test-first; red log before the kill points are implemented). Reuses the MG-558 harness.

## Phase 1: Setup

- [X] T001 Register `test_crash_after_dispatch` in tests/fault_injection.cmake (links mg_gui mg_qtsupport mg_workspace_qt, MG_FAULT_DISPATCH_CHILD, RUN_SERIAL, TIMEOUT 600)
- [X] T002 [P] Research note docs/round3/research/mg-559-crash-after-dispatch.md (S910, S911 plus reused S459, S556, S791)

## Phase 2: User Story 1 - uncertain request visible, not resent (P1)

- [X] T003 [US1] Slots `inCall`, `responseBeforeReceipt`, `receiptInTransaction` in tests/fault/test_crash_after_dispatch.cpp (written first; red log .autonomy/evidence/MG-559/red.log against the MG-558 helper, which does not know these points)
- [X] T004 [US1] Points `in-call` (adapter after-line hook), `response-before-receipt` (sender callback after an ok answer) and `receipt-in-transaction` (ACK with proposedEnvelopeHash, statement hook blocks before COMMIT of recordReceipt) in tests/fault/fault_dispatch_child.cpp

## Phase 3: User Story 2 - no refund assumption (P1)

- [X] T005 [US2] Ledger state unchanged after reopen per point; accounted figure unchanged after abandon (second song, response-before-receipt) in `abandonKeepsChargeAndRetryIsExplicit`

## Phase 4: User Story 3 - explicit retry (P1)

- [X] T006 [US3] Retry without acknowledgement refused (0 attempts); acknowledged retry sends exactly 1 and is charged on top

## Phase 5: User Story 4 - sensitivity (P2)

- [X] T007 [US4] Slot `sensitivity`: refund (open ledger attempt settled failed-unsent), automatic resend, lost record reported; helper output privacy scan in cleanupTestCase

## Phase 6: Polish

- [X] T008 Build Release, run `ctest -R "^test_crash_after_dispatch$"` plus the MG-558 suite; save logs in .autonomy/evidence/MG-559/
- [X] T009 Evidence log .autonomy/evidence/MG-559/evidence.log (points, counts, limits); research_check and governance/docs checks

## Dependencies

Setup -> US1 -> US2/US3 (same test file, sequential) -> US4 -> Polish. MVP = US1.
