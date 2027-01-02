# Tasks: The Run page's Cost column

**Input**: [plan.md](plan.md), [spec.md](spec.md). A box is ticked only from a log or a reader's report (TICK-RULE).

**How it really went**: test and code were written together (commit 1bf4abbc53). The test was not run red before the code. It passed afterwards in `C:/GIT/MidiGenesis-tmp/closeout/build-logs-small-s2/own-1.log`. This list was completed after the code.

**Taken out (ruling 666)**: src/gui/factory_run_page.cpp and tests/gui/test_factory_panel.cpp stand as they were before this feature, until the owner's yes of T007. So T001 to T003, T010 and the page's part of T004 aren't in the program; the whole state is kept on branch feat/small-s2-full-parked (98b28aa5ac). In the program is only the runner's part of T004: it stores the cached input.

## Phase 1: User Story 1, the cost (P1)

Independent test: slot runPageCostIsTheRunnersCost.

- [ ] T001 [US1] Test of the amounts, "unknown" and the too small amount in tests/gui/test_factory_panel.cpp (FR-001 to FR-004)
- [ ] T002 [US1] Read `cost_usd_eq` in src/gui/factory_run_page.cpp

## Phase 2: User Story 2, the tokens (P2)

- [ ] T003 [US2] Test of the sum in tests/gui/test_factory_panel.cpp (FR-005, the counting)
- [ ] T004 [US2] Store the cached input in src/ai/factory/factory_run.cpp and count it in src/gui/factory_run_page.cpp

## Phase 3: Finish

- [ ] T005 Green log of test_factory_panel and core.factory_run: own-1.log
- [ ] T006 Planted faults, only after the owner's yes, none run: closeout/plants-small/4563-old-field.patch and 4563-zero-for-unknown.patch must turn runPageCostIsTheRunnersCost red
- [ ] T007 The owner's yes for the words "unknown" and "< 0.0001" in the Cost column (ruling 658 b). The feature doesn't join before
- [ ] T008 Test that the runner itself stores both cached counts of a reported answer, and leaves them out when there are none, in tests/core_standalone/factory_run_check.cpp (FR-005, the storing; today the test writes the record by hand)
- [ ] T009 Cached input outside the Run page, the rest of addition V-4 of the ledger: NOT done. src/ai/factory/factory_song_usage.cpp:67 sums `input_tokens` alone; the AI actions and the plan and role sessions have to be looked through as well (src/gui/ai_connection.cpp:882, src/orchestration/llm_song_plan.cpp:1119, src/orchestration/coordinator.cpp:683, src/orchestration/autonomy/autonomy_loop.cpp:714 add the new input without the cached one). The feature isn't recorded as done without this (ruling 658 e)

## Dependencies

T001 with T002, T003 with T004, then T005 to T009 in any order.

## Checked against the code (implement step, 2027-01-01, tip dafbded54b; no code changed, no box ticked)

- T001, T003: present, tests/gui/test_factory_panel.cpp, slot runPageCostIsTheRunnersCost. The case "under way" is tested only by taking the cost out of a finished record.
- T002, T004: present, src/gui/factory_run_page.cpp:703-712 and 741-745, src/ai/factory/factory_run.cpp:3006-3008.
- T005: the log names both tests as passed. T006 not run. T007 no answer yet. T008 and T009 not done.
- The checklists were open on purpose when this step ran; the coordinating session asked for that order.

## Phase 4: Convergence

- [ ] T010 Show "unknown" instead of an empty Cost column for a song that was sent and whose answer never came, per FR-002 (partial). Its record stays at "sending" without a cost (src/ai/factory/factory_run.cpp, the record written before the send), and costText in src/gui/factory_run_page.cpp:704 takes every record without a cost for a song under way. Test in tests/gui/test_factory_panel.cpp: the same record once as being made and once as uncertain. Built, also for a song whose record is gone. Red: C:/GIT/MidiGenesis-tmp/closeout/build-logs-small-s2/mends-red-qt.log, test_factory_panel. Green: C:/GIT/MidiGenesis-tmp/closeout/build-logs-small-s2/mends-green.log
- [ ] T011 Planted fault for T010, only after the owner's yes, not run: closeout/plants-small/4563-unanswered-is-empty.patch must turn runPageCostIsTheRunnersCost red
