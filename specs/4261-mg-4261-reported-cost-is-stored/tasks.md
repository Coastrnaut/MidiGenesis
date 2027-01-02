# Tasks: A reported cost stands in the batch record

**Input**: [plan.md](plan.md), [spec.md](spec.md). A box is ticked only from a log or a reader's report (TICK-RULE).

## Phase 1: User Story 1 (P1)

- [ ] T001 [US1] Six cases (amount, 0, none, below 0, not finite, failed song) in tests/core_standalone/factory_run_check.cpp
- [ ] T002 [US1] `benchPart` takes the reported cost in include/midigenesis/ai/factory.h and src/ai/factory/factory_cells.cpp
- [ ] T003 [US1] One reading for both places in src/ai/factory/factory_run.cpp

## Phase 2: Finish

- [ ] T004 Sentence about older records in docs/cli/README.md (waits for the owner's yes)
- [ ] T005 Green log of core.factory_run and the factory cells tests
- [ ] T006 Fault patches closeout/plants-small/4261-*.patch, run after the owner's yes

## Dependencies

T001 before T002 and T003; then T004 to T006.
