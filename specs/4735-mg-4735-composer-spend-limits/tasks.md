# Tasks: every paid page of a window shares one limit and one count

**Input**: Design documents from `/specs/4735-mg-4735-composer-spend-limits/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/shared-count.md, quickstart.md; the test window
tests/support/studio_accounts.h

**Tests**: required (FR-010): red against today's limits and counts, a stand-in provider only.

**Boxes**: a box is ticked only from the file or a build or test log.

## Phase 1: Setup

- [x] T001 Register `backlog.mg_4735.*` in tests/qt/CMakeLists.txt after the MG-4287 block, and `core.mg_4735_shared_count.*` in tests/privacy_provider.cmake

## Phase 2: Foundational

- [x] T002 Core test in tests/core_standalone/shared_spend_count_check.cpp: threads never pass a request, token or cost limit together; a request that was not sent frees what was held; a broken connection and an answer without a report of use keep the estimate; an HTTP error counts one request and no cost (a control: as before); an unknown price on its way refuses under a cost limit; a batch is held in one step and seen by the others; every sentence of contracts/shared-count.md, each under 300 bytes with the role's code
- [x] T003 `SpendCount` ("booked", "reserved", "batches"; "never negative") and `BudgetedProvider::shareCount`: look, hold, book, in include/midigenesis/ai/budget.h and src/ai/keys/budget.cpp
- [x] T004 `limitReachedText` in include/midigenesis/ai/budget.h and src/ai/keys/budget.cpp; the page of each limit from `studioChainLimits` in src/qt/studioprefs.cpp
- [x] T005 The option `spendCount` in place of `budgetSession` in include/midigenesis/qt/provider_factory.h and src/qt/provider_factory.cpp
- [x] T006 `parameterLimits` in include/midigenesis/qt/provider_parameters.h and src/qt/provider_parameters.cpp; `applySpendSafety` reads both pages itself in src/gui/mainwindow.h and src/gui/mainwindow.cpp
- [x] T007 The window's count per way, `spendCount(kind)`, set in `enterInSongRecord` for every page, in place of the pages' own counts, in src/gui/mainwindow.h, src/gui/mainwindow.cpp and src/gui/ai_connection.cpp
- [x] T026 `parameterLimits` refuses with the reason when the stored parameters page cannot be read, in src/qt/provider_parameters.cpp (FR-007); test in tests/gui/test_mg4735_one_count.cpp: nothing is sent and the session names the page
- [x] T027 The texts for an open batch, a batch without a price and a billable model without a price (each at most 300 bytes with the role's code) in src/ai/keys/budget.cpp; the Models panel's request limit with the same sentence in src/qt/consent.cpp, passed on by src/orchestration/roles/role.cpp and src/gui/ai_song_flow.cpp

## Phase 3: User Story 1 - A resumed run gets what is left (P1)

**Goal**: the count survives the interruption.

**Independent Test**: `ctest -R "^backlog\.mg_4735\.resume"`

- [x] T008 [US1] The limit's sentence in the role's reason, and so in the session's log, in src/orchestration/roles/role.cpp
- [x] T009 [US1] Tests in tests/gui/test_mg4735_one_count.cpp with N = 3: N-1 used in the flow, an interrupted run, the button "Resume interrupted run", 1 more request, the sentence in the session's log with N, what is used and the page; for the request limit of the Provider studio, the request and the token limit of the parameters page, and a cost limit
- [x] T010 [US1] Test in tests/gui/test_mg4735_one_count.cpp: a new window starts a new count; with a limit of 2 on the parameters page and 1 request used there, the resumed run sends 1 more (red with today's limits)

## Phase 4: User Story 2 - Every page draws on the same limit (P1)

**Goal**: one count in every order and for every page.

**Independent Test**: `ctest -R "^backlog\.mg_4735\.(ordinary|run_then|smaller|local|count_goes|compose|other_pages|lost)"`

- [x] T011 [US2] The flow passes the sentence on in src/gui/ai_song_flow.cpp; Generate > Compose shows it in place of its own wording in src/gui/mainwindow.cpp
- [x] T012 [US2] Test connection takes both pages' limits and the window's count in src/gui/panels.h and src/gui/panels.cpp
- [x] T013 [US2] The status check and the batches take both pages' limits and the window's count in src/gui/provider_studio.h and src/gui/provider_studio.cpp; a batch is held with `holdBatch` before it is sent; the offer's refusal has the sentence, with an open batch named, in src/ai/provider/batch_route.cpp and src/ai/provider/batch_send.cpp
- [x] T028 [US2] One place decides about a batch (research R5): the sender gets what is used without held and open batches, in src/gui/provider_studio.cpp; tests in tests/gui/test_mg4735_one_count.cpp: with exactly enough room a batch is sent, with one unit too little it is not, for requests and cost, and the same for a second batch while the first is open, whose refusal says "with a batch that is still open" (SC-006); the refusal "as if nothing were cached" has the limit and its place, in tests/gui/test_uncached_counter.cpp
- [x] T029 [US2] What the limits count is said beside them in src/gui/provider_studio.cpp and src/gui/provider_parameters_panel.cpp; the Provider studio shows what all pages used and takes it off the batch offer's allowance, and its "Limits:" line has the limits that hold from both pages (FR-012); test in tests/gui/test_mg4735_one_count.cpp
- [x] T014 [US2] Tests in tests/gui/test_mg4735_one_count.cpp: flow then an ordinary run with each kind of limit; an ordinary run then the flow's own plan request with the text the flow shows; the smaller of two limits, with the name of its page in both directions; Generate > Compose follows the token limit of the parameters page (a request limit is also copied to the Models panel and would not show the fault); the count goes on when a price, a limit or the song changes (FR-004)
- [x] T015 [US2] Test in tests/gui/test_mg4735_one_count.cpp: a local model has one count for the flow and the session, set on the parameters page (red with separate counts), and Claude's count is not touched
- [x] T016 [US2] Tests in tests/gui/test_mg4735_one_count.cpp: after N requests in the flow an AI verb (with Max cost and a price, or its own journal refuses first), Generate > Compose, Test connection, the status check and a batch send nothing and show the sentence
- [x] T017 [US2] Test of FR-007 in tests/gui/test_mg4735_one_count.cpp: a lost limit refuses a composer run, a failed request is not sent again, and no other provider is contacted; every request that was sent has one entry in the song's cost record (FR-009). All of it is a control: it is not red without the count

## Phase 5: User Story 3 - Two pages at the same time (P1)

**Goal**: nothing is spent twice.

**Independent Test**: `ctest -R "^(backlog\.mg_4735\.same_time|core\.mg_4735)"`

- [x] T018 [US3] Tests in tests/gui/test_mg4735_one_count.cpp: the flow's connection and the composer session's run send at the same time, with a request limit (20 repetitions) and with a cost limit; the words about a request on its way
- [x] T019 [US3] Tests in tests/gui/test_mg4735_one_count.cpp: a request of an AI verb, Generate > Compose, Test connection and the status check is held on its way with a limit of N while the flow and the composer session send: N requests in all, then the refusal; and a batch that is open counts for the flow and the composer session
- [x] T030 [US3] Test in tests/gui/test_mg4735_one_count.cpp: a limit that is lowered while a composer run is going holds from the next run

## Phase 6: User Story 4 - The person learns what was not done by the AI (P2)

**Goal**: offline work is never taken for the model's.

**Independent Test**: `ctest -R "^backlog\.mg_4735\.offline"`

- [x] T020 [US4] `limitText` of a role's outcome in include/midigenesis/orchestration/role.h, include/midigenesis/orchestration/coordinator.h and src/orchestration/coordinator.cpp; the sentence about offline roles in src/gui/composer_session.cpp
- [x] T021 [US4] Test in tests/gui/test_mg4735_one_count.cpp: a run that a limit stops says before the approval how many roles were done offline, which and why, and sends nothing more; a run without a limit says nothing of it
- [x] T031 [US4] The offline roles in the stored session: `offline_roles` ("at most as many as a session has tasks"; "one without offline roles is written byte for byte as before") and `offline_by_limit` in include/midigenesis/workspace/session_record.h and src/workspace/session_record.cpp; written, shown after a restart and after Cancel, and marked in each row, in src/gui/composer_session.h and src/gui/composer_session.cpp. The changes that are handed over during the run carry the limit's sentence (`limitText` of a change, src/orchestration/coordinator.cpp), so that the record written then has both fields. Approving a restored change that is marked names the offline engines as its maker
- [x] T032 [US4] Tests in tests/gui/test_mg4735_one_count.cpp: close, open, read the text and the marks before the approval; the same after Cancel while nothing runs; the song's files as they are while the run is going (the state after a kill), opened again: the text, the marks and the maker named at the approval; the Models panel's request limit gives the same sentence with its page

## Phase 7: Polish & Cross-Cutting Concerns

- [x] T022 Planted faults, each red and then green again, logs in the report: today's composer supplier (limits and own count) against every group of tests/gui/test_mg4735_one_count.cpp; `applySpendSafety` without the parameters page against the Generate > Compose test; the flow's count inside its connection against the test that the count goes on; each other page with a count of its own against T016 and T019; look and hold apart in src/ai/keys/budget.cpp against the threads; the sentence left out of the role's reason against T009; the offline roles left out of the outcome against T021; not stored against T032; not stored during the run against its kill test; the open batches added twice against T028
- [x] T023 Tests of the touched areas (budget, provider factory, provider studio, batches, panels, composer session, AI song flow, AI connection, MG-4280, MG-4287, MG-4207) and the product guards, tests/ (Log: gate 9, MG-1807 run 20261227T051050Z at 609765cd20, 5055 of 5055.)
- [x] T024 The guide says that all pages share one limit, what a new window and a local model do, and what holds without a limit of the person's own, in docs/guides/ai-composer.md
- [x] T025 Generated lists in a separate last commit (test census, test audit, interface index) (ticked 2026-12-26 from the log join-r2/g9/summary.txt, 23:16 to 23:18: UI inventory, interface index and test audit renewed on 808b34c2de; they are the last commit of gate 9's candidate)

## Dependencies & Execution Order

- T001 and T002 first; T003 before T004 and T005; T005 and T006 before T007.
- US1 to US4 need phase 2. T021 needs T008. They share one test file, so they are written one after the other.
- T026 and T027 before the tests of US1. T028 needs T013; T031 needs T020; T032 needs T031.
- T022 after all stories; T025 last. Numbers from T026 were added after the outside judgement J4735b; the place in the list gives the order.

## Parallel Example

T012 (Test connection) and T013 (Provider studio) are in different files and can be written at the same time.

## Implementation Strategy

Phase 2 already gives every page the one count. US1 shows the reported fault gone, US2 and US3 prove it for the other pages, US4 adds the announcement.

## Phase 8: Convergence

- [x] T033 The limits of the parameters page are part of what a kept connection and a verb's session are recognised by (include/midigenesis/qt/provider_parameters.h, src/qt/provider_parameters.cpp, src/gui/mainwindow.cpp, src/gui/ai_connection.cpp) per FR-001, FR-007 (partial)
- [x] T034 Tests in tests/gui/test_mg4735_one_count.cpp: a request over the flow's connection, one of a verb and a verb's preview, then the page's request or token limit lowered, raised, or no longer readable: the very next request follows it per US2/AC9, SC-001 (partial)
- [x] T035 Test in tests/qt/test_consent.cpp: a request that a layer further in refused uses up nothing of a connection's own request limit per FR-005 (partial)
- [x] T036 Planted faults for T033 (the flow's key and the verb session's key, one at a time) and T035, each red and then restored per SC-004 (partial)
