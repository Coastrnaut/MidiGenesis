# Tasks: The cost that is shown and booked is the true one

**Input**: Design documents from `specs/4842-mg-4842-costs-shown-and-booked-are-true/`

**Prerequisites**: plan.md, spec.md, research.md, data-model.md, contracts/true-costs.md

**Tests**: asked for; stand-in models only. The build runs elsewhere, so every task stays open until its log is known.

## Phase 1: Setup

- [ ] T001 Read every caller of `estimateCost` and note which ones price one request and which ones a total, for research.md

## Phase 2: Foundational

- [ ] T002 Add `answerStarted` to `ProviderFailure` in include/midigenesis/ai/provider.h and set it for the error event in src/ai/provider/stream.cpp
- [ ] T003 Add `isDatedVersionOf` and `estimateServedCost` in include/midigenesis/ai/budget.h and src/ai/keys/budget.cpp

## Phase 3: User Story 1 - An answer that breaks off is not booked as free (P1)

**Goal**: the amount set aside stays booked. **Independent test**: `core.api_verb_route`, `backlog.mg4842.ac01_begun_answer_in_a_stream`.

- [ ] T004 [P] [US1] Write `begunAnswerCase` (five kinds, 0.20384 USD; a status before the answer books 0; a billing error stops the route) in tests/ai/budget/api_verb_route_check.cpp
- [ ] T005 [P] [US1] Write `errorEventSaysTheAnswerHadBegun` in tests/qt/test_streaming_claude.cpp
- [ ] T006 [US1] Read `answerStarted` first in `settleFor`, and stop the route by the kind of failure, in src/ai/api_verb_route.cpp

## Phase 4: User Story 2 - The plan step shows what is set aside (P1)

**Goal**: the shown amount is the amount set aside. **Independent test**: `backlog.mg4842.ac02_*`.

- [ ] T007 [US2] Write the window tests (amount, no price, another reason, model on this computer) in tests/gui/test_mg4280_compose_limits.cpp
- [ ] T008 [US2] Give the line the request that the flow would send now, in src/gui/ai_song_flow.h, src/gui/ai_song_flow.cpp and src/gui/studio_shell.cpp, and price it in `StudioAiConnection::planLimitsText` (src/gui/ai_connection.cpp)
- [ ] T009 [US2] Replace the sentence by the wording of the contract, in a commit of its own, in src/gui/ai_connection.cpp

## Phase 5: User Story 3 - A long request to Claude Haiku 5.5 is not priced too low (P2)

**Goal**: unknown cost above 100,000 prompt tokens. **Independent test**: `backlog.mg4842.ac03_long_haiku`.

- [ ] T010 [P] [US3] Write part `haiku` in tests/core_standalone/mg4842_true_costs_check.cpp: the limit, cached input, dated name, another model, refused before a send
- [ ] T011 [US3] Check the limit in `estimateCost`, and give the refusal its reason, in src/ai/keys/budget.cpp

## Phase 6: User Story 4 - One request has one cost (P2)

**Goal**: 0.08 USD everywhere. **Independent test**: `backlog.mg4842.ac04_one_cost`.

- [ ] T012 [P] [US4] Write part `served` in tests/core_standalone/mg4842_true_costs_check.cpp: the song's record, the session's counter, the audit export and the cost review
- [ ] T013 [US4] Use `estimateServedCost` in src/workspace/provider_budget.cpp, src/ai/consent/audit.cpp (with `priced_as`) and src/ai/consent/audit_cost.cpp

## Phase 7: User Story 5 - The AI verbs book a declined answer and name the currency (P3)

**Goal**: 0.041 USD booked; EUR named. **Independent test**: `core.api_verb_route`.

- [ ] T014 [P] [US5] Write `declinedAnswerCase` and the EUR part of `consentTextCase` in tests/ai/budget/api_verb_route_check.cpp
- [ ] T015 [US5] Charge a declined answer with a known cost and add `Preview::currency` in include/midigenesis/ai/api_verb_route.h and src/ai/api_verb_route.cpp

## Phase 8: Polish

- [ ] T016 Register the tests in tests/core/CMakeLists.txt and tests/qt/CMakeLists.txt
- [ ] T017 Build `mg_core_tests` and `mg_studio_tests` and run the tests of quickstart.md
- [ ] T021 [US3] Say the reason of a long Haiku 5.5 request in the AI verbs (`ApiVerbRoute::preview`, src/ai/api_verb_route.cpp), with `longPromptCase` on both sides of the limit in tests/ai/budget/api_verb_route_check.cpp
- [ ] T018 Run the planted faults, one for each repair, and note the red tests of each
- [ ] T019 Run the area tests after the last merge of the integration branch
- [ ] T020 Renew the generated lists in a last commit of their own

## Dependencies

T002 before US1; T003 before US4; T010 to T011 before the third case of T007. The stories are otherwise independent. T017 to T020 come last, in this order.

## Parallel example

T004, T005, T010 and T012 touch different files (T010 and T012 share one and follow each other).

## Implementation strategy

US1 closes the only case that is counted too low and can join alone. US2 corrects what the person sees; US3 to US5 follow.

## Taken over on the state of 2026-12-31

- T002, T004, T005 and T006 are delivered by MG-5240 (`settleFor` uses the shared cost rule; test `costWithoutUsageCase` in tests/ai/budget/api_verb_route_check.cpp). `answerStarted` is not needed.
- T003: main already has `billedModel` (MG-4969) with the same rule, so `isDatedVersionOf` and `estimateServedCost` were not added. Eight digits count as a date, whatever they are.
- T021: a long Haiku 5.5 request is refused by the AI verbs; the words with the reason (wording 5 of the contract) wait for the owner.
- [ ] T022 [US3] An answer whose prompt turned out longer than 100,000 tokens keeps the held amount in the session's counter and in a batch (src/ai/keys/budget.cpp, src/ai/provider/batch_send.cpp), with a test in mg4842_true_costs_check part `haiku`
