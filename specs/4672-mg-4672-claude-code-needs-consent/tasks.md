# Tasks: Claude Code can't go online before its consent

**Input**: [plan.md](plan.md), [spec.md](spec.md). A box is ticked only from a log or a reader's report (TICK-RULE).

## Phase 1: User Story 1, no call without consent (P1)

- [ ] T001 [US1] Name the existing test of `consent.required` in src/ai/cli_send_guard.cpp and its green log

## Phase 2: User Story 2, the addresses (P2)

- [ ] T002 [US2] Eight rows in tests/qt/test_netpolicy.cpp
- [ ] T003 Green log of test_netpolicy
- [ ] T004 Fault patches closeout/plants-small/4672-*.patch, run after the owner's yes

## Dependencies

T002 before T003; T004 last.
