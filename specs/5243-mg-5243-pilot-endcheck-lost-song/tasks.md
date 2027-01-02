# Tasks: The end check finds a lost song behind the pilot

**Input**: [plan.md](plan.md), [spec.md](spec.md). A box is ticked only from a log or a reader's report (TICK-RULE).

## Phase 1: User Story 1 (P1)

- [ ] T001 [US1] Four lost cases, one start taken back and one song never started in tests/core_standalone/factory_endcheck_check.cpp
- [ ] T002 [US1] The look at the event log in src/ai/factory/factory_endcheck.cpp

## Phase 2: Finish

- [ ] T003 The new code in docs/cli/README.md (waits for the owner's yes)
- [ ] T004 Green log of the end check test
- [ ] T005 Fault patch closeout/plants-small/5243-counts-as-not-run.patch, run after the owner's yes

## Dependencies

T001 before T002; then T003 to T005.
