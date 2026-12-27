# Tasks: The approval of a batch names what a restart costs (MG-4397)

**Input**: Design documents from `specs/4397-mg-4397-batch-approval-names-restart-cost/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/approval-text.md

**Tests**: an approval text about money must be true, so the behaviour is tested as well as the text; tests first, seen to fail without the text.

**A box is ticked only from a log; the log's name stands beside it.**

## Phase 1: Setup

- [x] T001 The plan's fingerprint for one fixed batch, taken with a program from before this change, stands in the test, tests/cli/factory_ask.cmake (two programs, drops 1996e5c352 and 751711186f, the same fingerprint: fingerprint-before.log)

## Phase 2: Foundational

- [X] T002 The constant with the text, include/midigenesis/ai/factory.h (reader tick02, 2026-12-24: include/midigenesis/ai/factory.h:110)

## Phase 3: User Story 1 - The approval says what comes later (P1)

**Goal**: the text stands in all eight places.

**Independent Test**: plan a batch in each window and with each command.

- [X] T003 [US1] Test of the five outputs and the help: the text once, as a line of its own; "nothing is resent" gone from `factory ask`; the other lines as they were, tests/cli/factory_ask.cmake (reader tick02, 2026-12-24: cli.factory_ask Passed)
- [X] T004 [P] [US1] Test of the window **Make a batch of songs**: the text stands in the plan before the approval; "nothing is resent" is gone, tests/gui/test_factory_ask.cpp (reader tick02, 2026-12-24: test_factory_ask Passed)
- [X] T005 [P] [US1] Test of the tab **Song factory**: the text stands with the fingerprint before the approval, tests/gui/test_factory_panel.cpp (reader tick02, 2026-12-24: test_factory_panel Passed)
- [X] T006 [US1] The outputs and the help; what is sent and when stays (FR-007), src/cli/factory_batch_cli.cpp (reader tick02, 2026-12-24: src/cli/factory_batch_cli.cpp:154, :256, :278, :351, :597)
- [X] T007 [P] [US1] The window, src/gui/factory_ask_view.cpp (reader tick02, 2026-12-24: src/gui/factory_ask_view.cpp:165)
- [X] T008 [P] [US1] The tab, src/gui/factory_run_page.cpp (reader tick02, 2026-12-24: src/gui/factory_run_page.cpp:345)

## Phase 4: User Story 2 - The text is true (P1)

**Goal**: each case does what the text says.

**Independent Test**: a batch with songs in different states; start again, rerun, plan again.

- [X] T009 [US2] Test on the command line: with a finished, a held, a refused, a failed, an uncertain and a not tried song a second start sends exactly 1; a rerun sends exactly 1 with the same request; the same songs in a new folder have a new plan and all are sent, tests/cli/factory_ask.cmake (reader tick02, 2026-12-24: tests/cli/factory_ask.cmake:147-180; cli.factory_ask Passed)
- [X] T010 [P] [US2] Test in the window: a rerun runs under the same approval; a new plan needs its own, tests/gui/test_factory_panel.cpp (reader tick02, 2026-12-24: test_factory_panel Passed)

## Phase 5: User Story 3 - Nothing that was approved changes (P1)

**Goal**: running batches go on.

**Independent Test**: the fingerprint of T001.

- [X] T011 [US3] Test: the same batch has the fingerprint of T001, and the text is in no file of the run folder, tests/cli/factory_ask.cmake (reader tick02, 2026-12-24: tests/cli/factory_ask.cmake:133-137; cli.factory_ask Passed)

## Phase 6: Polish

- [X] T012 [P] The guides name the three cases, docs/cli/README.md, docs/guides/ai-composer.md, docs/guides/privacy-security.md (reader tick02, 2026-12-24: docs/cli/README.md:765, docs/guides/ai-composer.md:1779, docs/guides/privacy-security.md:321)
- [ ] T013 Planted fault `planted-4397-text-missing.patch`: exactly T003 to T005 fail, include/midigenesis/ai/factory.h
- [X] T014 Planted fault `planted-4397-restart-sends-failed.patch`: T009 fails, src/ai/factory/factory_run.cpp (reader PL, 2026-12-24: plant log spec-handover/MG-4397-plants-run-2026-12-24/planted-4397-restart-sends-failed.log: only cli.factory_ask fails, at factory_ask.cmake:164; baseline-67d7c515.log 3 of 3 passed)
- [X] T015 Planted fault `planted-4397-text-in-plan.patch`: T011 fails, src/ai/factory/factory_run.cpp (reader PL, 2026-12-24: plant log spec-handover/MG-4397-plants-run-2026-12-24/planted-4397-text-in-plan.log: only cli.factory_ask fails, at factory_ask.cmake:124; baseline-67d7c515.log 3 of 3 passed)
- [X] T016 The tests of the changed areas and of lists, guides and rules pass with current programs, tests/cli/CMakeLists.txt (reader tick02, 2026-12-24: gate 2 test-product.log, cli.factory_*, test_factory_ask, test_factory_panel and the docs.* and governance.* product guards Passed)

## Dependencies & Execution Order

T001 needs a program from before the change. T002, then the tests T003 to T005 and T009 to T011, then T006 to T008. T012 at any time. T013 to T016 last.

## Parallel Example

T004, T005, T007 and T008 are in different files. T012 needs no code.

## Implementation Strategy

User story 2 is true today and is tested first; user story 1 then says it; user story 3 guards the batches that are running.

## Gate 4c review (2026-12-25)

- T013 stays open: the plant run (spec-handover/MG-4397-plants-run-2026-12-24, ctest -R factory_ask) turned cli.factory_ask and test_factory_ask red but never ran test_factory_panel (T005), so 'exactly T003 to T005' is not shown. On 2026-12-26 (432cb8db7c, C:/GIT/MidiGenesis-tmp/slot4-next/plbatch1-4397-test.log) cli.factory_ask, test_factory_ask and test_factory_panel were all red. Only these three ran with the fault, so whether no other test fails is for a reviewer to accept.
