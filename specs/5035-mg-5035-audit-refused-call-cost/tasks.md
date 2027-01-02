# Tasks: A call that was never sent costs nothing in the audit export

**Input**: [plan.md](plan.md), [spec.md](spec.md). A box is ticked only from a log or a reader's report (TICK-RULE).

## Phase 1: User Story 1 (P1)

- [ ] T001 Register backlog.mg5035.not_sent_costs_nothing in tests/privacy_provider.cmake
- [ ] T002 [US1] Refused calls, doubtful calls and a mixed group in tests/ai/audit/audit_export_identity_check.cpp
- [ ] T003 [US1] `neverSent` and the two members in src/ai/consent/audit.cpp

## Phase 2: Finish

- [ ] T004 Green log of the new test and of the other audit export tests (bytes as before)
- [ ] T005 Fault patches closeout/plants-small/5035-*.patch, run after the owner's yes

## Dependencies

T001 and T002 before T003; then T004 and T005.
