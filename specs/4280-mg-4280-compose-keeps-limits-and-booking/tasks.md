# Tasks: Generate > Compose keeps the person's limits and is entered in the song's cost record

**Input**: Design documents from `/specs/4280-mg-4280-compose-keeps-limits-and-booking/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/compose-spend.md, quickstart.md

**Tests**: asked for (FR-009); they are written before the fix.

**Boxes**: a box is ticked only from a build or test log. Building waits for the lead's go.

## Phase 1: Setup

- [X] T001 Register the named tests `backlog.mg_4280.*` (one per test function, offscreen, qt-offscreen lock, 300 s) in tests/qt/CMakeLists.txt

## Phase 2: Foundational (needed by both stories)

- [X] T002 Test helpers in tests/gui/test_mg4280_compose_limits.cpp: studio window with a temporary workspace folder and an in-memory credential store holding an invented key, Provider studio settings, a MOCK adapter that counts requests and reports 1000 input and 200 output tokens, Compose through its dialog

## Phase 3: User Story 1 - My limits hold for Generate > Compose (P1)

**Goal**: a request that could cross a limit is never sent, over all Compose jobs of the window.

**Independent test**: `ctest -R "^backlog\.mg_4280\..*limit"`

- [X] T003 [US1] Red tests in tests/gui/test_mg4280_compose_limits.cpp: token limit and cost limit on both ways (0 requests, offline song, one notice naming the limit and "nothing was sent"); request limit 1 with two Compose jobs started one right after the other (1 request); cost limit without a price (0 requests); unusable first answer with a request limit of 1 (1 request, the notice says so); no limits (2 requests)
- [X] T004 [US1] `BudgetSession` ("read and written only while `turn` is held") and `BudgetedProvider::continueFrom` in include/midigenesis/ai/budget.h
- [X] T005 [US1] `ProviderChainOptions::budgetSession` in include/midigenesis/qt/provider_factory.h; src/qt/provider_factory.cpp starts the budget layer from it
- [X] T006 [US1] Both Compose jobs in src/gui/mainwindow.cpp call `applySpendSafety` and pass its limits, prices and approval on; one session per way in src/gui/mainwindow.h; wait for the turn, cancellable; store the used ledger after the plan; remove `applyStudioPricing`
- [X] T007 [US1] The note for a plan stopped by a limit or by the record in src/gui/mainwindow.cpp, per contracts/compose-spend.md

## Phase 4: User Story 2 - The song's cost record shows what Compose used (P1)

**Goal**: one entry per request, made before it is sent, completed after the answer.

**Independent test**: `ctest -R "^backlog\.mg_4280\..*record"`

- [X] T008 [US2] Red tests in tests/gui/test_mg4280_compose_limits.cpp: at the moment the request reaches the MOCK the song's record holds an open entry; afterwards it is completed with 1000/200 tokens; an entry that cannot be written means 0 requests and a notice that says so
- [X] T009 [US2] Both Compose jobs in src/gui/mainwindow.cpp pass the entry binding of `applySpendSafety` on

## Phase 5: Polish

- [X] T010 [P] Patches planted-4280-limit-ignored.patch and planted-4280-no-booking.patch in C:/GIT/MidiGenesis-tmp/spec-handover; each applies to the finished tree and makes its tests fail
- [ ] T011 Merge check with `git merge-tree` against fix/mg-4227-layer2 and feat/mg-4260-3939-one-answer-rule (src/gui/mainwindow.cpp, src/qt/provider_factory.cpp)
- [X] T012 Configure and build Release after the lead's go
- [ ] T013 Run `^backlog\.mg_4280\.` green, and red with the fix's part taken out (limit ignored, no booking, limit counted per press). Two cases are never red: `no_limit_sends_both`, a control, and `cancelled_wait_sends_nothing`, which guards new code
- [X] T014 Run the neighbours: provider factory, budget, provider entry points, key file panel, MG-4051, spend safety, AI connection, streaming studio (2026-12-30: gate run 20261230T071838Z at 28eb1d3d34, test-product.log: test_provider_factory, test_budget, test_provider_entrypoints, test_key_file_panel, test_mg4051_compose_fallback_announced, gui.r6_composer_respects_session_limits, gui.r6_cost_panel_shows_spend, test_ai_connection_e2e, test_ai_connection_wiring, test_streaming_studio Passed)

## Dependencies

- T001, T002 → T003, T008 (tests) → T004 → T005 → T006 → T007, T009 → T010, T011 → T012 → T013, T014.
- US2 uses the same call as US1 (T006); its tests are independent.

## Parallel example

T010 and T011 can run side by side once T009 is written.

## Implementation strategy

User Story 1 alone already stops spending past a limit. User Story 2 adds one line per job and its tests. Both go in together.

## Phase 6: Convergence

- [X] T015 Test in tests/gui/test_mg4280_compose_limits.cpp: a raised request limit lets exactly the difference through, what was used before still counts per Edge Cases "limit is changed" (partial) (2026-12-30: gate run 20261230T071838Z at 28eb1d3d34, test-product.log: backlog.mg_4280.request_limit_over_two_composes Passed, limit 1 raised to 2)
- [X] T016 Test in tests/gui/test_mg4280_compose_limits.cpp: the limits hold with no song workspace open per Edge Cases "no song workspace" (partial)
