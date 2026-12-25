# Tasks: the composer session and the AI song flow share one limit and one count

**Input**: Design documents from `/specs/4735-mg-4735-composer-spend-limits/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/shared-count.md, quickstart.md; the test window
tests/support/studio_accounts.h

**Tests**: required (FR-010): red first against today's composer supplier, a stand-in for Claude only.

**Boxes**: a box is ticked only from the file or a build or test log.

## Phase 1: Setup

- [ ] T001 Register `backlog.mg_4735.*` in tests/qt/CMakeLists.txt after the MG-4287 block, and `core.mg_4735_shared_count` beside the budget check of the core tests

## Phase 2: Foundational

- [ ] T002 Core test of the count: threads never pass a request, token or cost limit together; a request that was not sent frees what was held; no reported use books the worst case; an unknown price on its way refuses under a cost limit; the text about a request on its way, in tests/core_standalone/shared_spend_count_check.cpp
- [ ] T003 `SpendCount` ("booked", "reserved"; "never negative") and `BudgetedProvider::shareCount`: look, reserve, book, in include/midigenesis/ai/budget.h and src/ai/keys/budget.cpp
- [ ] T004 The option `spendCount` in include/midigenesis/qt/provider_factory.h and src/qt/provider_factory.cpp
- [ ] T005 `applySpendSafety` reads the parameters-page limits itself, for every caller, in src/gui/mainwindow.h, src/gui/mainwindow.cpp and src/gui/ai_connection.cpp
- [ ] T006 The window's count per way, `spendCount(kind)`, taken by the flow's connection (src/gui/ai_connection.cpp) and by the composer session's provider in place of `sessionClaudeSpend_` and `sessionLocalSpend_` (src/gui/mainwindow.h, src/gui/mainwindow.cpp)

## Phase 3: User Story 1 - A resumed run gets what is left (P1)

**Goal**: the count survives the interruption.

**Independent Test**: `ctest -R "^backlog\.mg_4735\.(resume|restart)"`

- [ ] T007 [US1] Tests in tests/gui/test_mg4735_one_count.cpp: N-1 used in the flow, an interrupted run, the button "Resume interrupted run", 1 more request, the text of the session's log; for the request limit of the Provider studio, the request and the token limit of the parameters page, and a cost limit
- [ ] T008 [US1] Test in tests/gui/test_mg4735_one_count.cpp: a new window starts a new count and the resumed run is limited by it

## Phase 4: User Story 2 - An ordinary composer run follows the same limits (P1)

**Goal**: one count in both orders.

**Independent Test**: `ctest -R "^backlog\.mg_4735\.(ordinary|flow_after|smaller|local|compose)"`

- [ ] T009 [US2] Tests in tests/gui/test_mg4735_one_count.cpp: flow then an ordinary run with each kind of limit; an ordinary run then the flow's own plan request, with the text the flow shows; the smaller of two limits; a local model with a count of its own; Generate > Compose follows the parameters page; the count goes on when a price, a limit or the song changes (FR-004); every request of both is in the song's cost record (FR-009)

## Phase 5: User Story 3 - Both at the same time (P1)

**Goal**: nothing is spent twice.

**Independent Test**: `ctest -R "^(backlog\.mg_4735\.same_time|core\.mg_4735)"`

- [ ] T010 [US3] Tests in tests/gui/test_mg4735_one_count.cpp: the flow's connection and the composer session's run send at the same time, with a request limit (20 repetitions) and with a cost limit; the text about a request on its way

## Phase 6: Polish & Cross-Cutting Concerns

- [ ] T011 Planted faults, each red and then green again: today's composer supplier (limits and own count) against every group of tests/gui/test_mg4735_one_count.cpp; look and reservation apart in src/ai/keys/budget.cpp against the threads
- [ ] T012 Tests of the touched areas (budget, provider factory, composer session, AI song flow, AI connection, MG-4280, MG-4287, MG-4207) and the product guards, tests/
- [ ] T013 The guide's sentence about limits agrees with one count, in docs/guides/ (or a note here that no sentence is wrong)
- [ ] T014 Generated lists in a separate last commit (test census, test audit, interface index)

## Dependencies & Execution Order

- T001 and T002 first; T003 before T004; T004 before T006; T005 before T006.
- US1, US2 and US3 need phase 2 and do not need each other. They share one test file, so they are written one after the other.
- T011 after all stories; T014 last.

## Parallel Example

T002 (core test) and T007 (window test) are in different files and can be written at the same time.

## Implementation Strategy

Phase 2 and US1 are the smallest useful part: they stop the double spending after a resume. US2 and US3 prove the same count for the other ways.
