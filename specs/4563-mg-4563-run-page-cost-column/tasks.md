# Tasks: The Run page's Cost column

**Input**: [plan.md](plan.md), [spec.md](spec.md). A box is ticked only from a log or a reader's report (TICK-RULE).

## Phase 1: User Story 1, the cost (P1)

Independent test: slot runPageCostIsTheRunnersCost.

- [ ] T001 [US1] Test of the amounts, "unknown" and the too small amount in tests/gui/test_factory_panel.cpp
- [ ] T002 [US1] Read `cost_usd_eq` in src/gui/factory_run_page.cpp

## Phase 2: User Story 2, the tokens (P2)

- [ ] T003 [US2] Test of the sum in tests/gui/test_factory_panel.cpp
- [ ] T004 [US2] Store the cached input in src/ai/factory/factory_run.cpp and count it in src/gui/factory_run_page.cpp

## Phase 3: Finish

- [ ] T005 Green log of test_factory_panel and core.factory_run
- [ ] T006 Fault patches closeout/plants-small/4563-*.patch, run after the owner's yes

## Dependencies

T001 before T002, T003 before T004, then T005, T006.
