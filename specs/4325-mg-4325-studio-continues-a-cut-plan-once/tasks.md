# Tasks: The studio finishes a plan that was cut at the length limit once

Tasks made again on 2026-12-23 through the Spec Kit skills; test names follow the spec's table.

**Input**: [spec.md](spec.md), [plan.md](plan.md), [research.md](research.md), [data-model.md](data-model.md), [contracts/words.md](contracts/words.md), [quickstart.md](quickstart.md)

**Order**: every test is written first and seen red against this version. The provider is always the scripted test provider; nothing is sent over a network.

## Phase 1: Setup

- [ ] T001 Merge main into `feat/mg-4325-studio-continues-a-cut-plan-once`; read `askForPlan`, `onReply` and `showOutcome` in src/gui/ai_song_flow.cpp, `ProviderChain::complete` in src/qt/provider_factory.cpp:190 and `requestPlan` in src/ai/ai.cpp

## Phase 2: Foundational

- [ ] T002 Add `precheck` and `reserve` to `AiSongFlow::Connection` in src/gui/ai_song_flow.h (default empty: no continuation, as today)
- [ ] T003 Fill both in `StudioAiConnection::songConnection` from the chain's `precheckPlan(plan, 1)` and `planPrecheckGate` in src/gui/ai_connection.cpp; a refusal returns its text

## Phase 3: User Story 1 - A cut plan is finished once (P1)

**Independent test**: cut once gives 2 sends and a plan in review; cut twice gives 2 sends and the cut-twice sentence.

- [ ] T004 [US1] Write red test `gui.ai_plan_cut_continued_once` (the spec's name) in tests/gui/test_ai_song_flow_cut_plan.cpp (offscreen studio as tests/gui/test_ai_song_flow.cpp, scripted provider answering with stop reason length limit): cut once (2 sends, plan in review, "continuing once" seen), cut twice (2 sends, no third, offline offered), cut then invalid (one repair as today), the continuation request bytes equal MG-1128's and use the same connection and consent (FR-007), stored files after the run hold raw text only where transcripts are on (FR-008); planted faults: continuation left off; a third send; a switched provider
- [ ] T005 [US1] Register it in tests/qt/CMakeLists.txt
- [ ] T018 [US1] Extend the test of T004 in tests/gui/test_ai_song_flow_cut_plan.cpp: while the question is open the cut part is on disk; No, Escape and a cancel give 1 send and the entry stays, also in a second window on the same folder; a folder that can't be written gives 1 send and no question; the text sent after Yes is byte-identical to MG-1128's; planted faults: the question skipped; stored only after the second request
- [ ] T019 [US1] `setAnswerKeeper` and `setContinuationAsk` in src/gui/ai_song_flow.h and .cpp, both called from the planner's next-request check; without either of them no continuation is sent
- [ ] T020 [US1] Give the flow both in src/gui/mainwindow.cpp (the window's `PlanAnswers`; the yes/no box of contracts/words.md) and mark the entry as used after a proposal
- [ ] T006 [US1] In `AiSongFlow::askForPlan` call `planner_->setContinuation({covered, connection.reserve})` after the precheck of the first request and its worst-case continuation, src/gui/ai_song_flow.cpp
- [ ] T007 [US1] In `AiSongFlow::onReply` show the continuing sentence of contracts/words.md when `ask_->continuation` is set, src/gui/ai_song_flow.cpp
- [ ] T008 [US1] In `AiSongFlow::showOutcome` word `provider.max_tokens` (once, twice) with the limit and "Raise Max tokens in the AI settings", through `announceFallback`, src/gui/ai_song_flow.cpp

## Phase 4: User Story 2 - The second request is paid for only if there is room (P1)

**Independent test**: limits with room for one request: the sentence before the send, a cut answer ends after 1 send.

- [ ] T009 [US2] Extend tests/gui/test_ai_song_flow_cut_plan.cpp: room for two (both checked before the first send), room for one (sentence before the send, 1 send), continuation refused by its own reservation (no send, `budget.tokens` sentence), continuation without answer (unknown, not sent again, also after reopen); planted fault: the precheck removed
- [ ] T010 [US2] The "room for one request only" sentence in the status before the send, and the `budget.tokens`/`continuation` end sentence, src/gui/ai_song_flow.cpp
- [ ] T011 [US2] `StudioAiConnection::planLimitsText`: replace "One repair request may follow." with the sentence of contracts/words.md, src/gui/ai_connection.cpp, and adjust any test that reads that line

## Phase 5: User Story 3 - Compose with a local model tells a cut answer (P2)

**Independent test**: scripted PlanProvider with a cut answer: 1 send, note names the cut.

- [ ] T012 [US3] Write red test `gui.compose_cut_not_resent` (the spec's name; cases in tests/unit/test_ai.cpp plus one Generate > Compose case in tests/gui/test_ai_song_flow_cut_plan.cpp): a cut answer gives 1 send, error `plan.cut`, the fallback note of contracts/words.md, no "rejected" text; an uncut invalid answer keeps today's retry; planted fault: the resend with "rejected"
- [ ] T013 [US3] Add `bool cut = false` to `ai::ProviderResponse` in include/midigenesis/ai/ai.h and set it in `ProviderChain::complete` (src/qt/provider_factory.cpp:190) and `OpenAiCompatibleProvider::complete` (src/qt/llm.cpp:760) when the stop reason is the length limit
- [ ] T014 [US3] Stop in `requestPlan` at a cut answer and word the note in `planWithFallback`, src/ai/ai.cpp

## Phase 6: Polish

- [ ] T015 [P] Guide (FR-009): the plan request paragraph of docs/guides/ai-composer.md says that a cut answer is continued once, what is checked before, and that Generate > Compose stops at a cut answer
- [ ] T016 Run `gui.ai_plan_cut_continued_once`, `gui.compose_cut_not_resent`, `gui.ai_song_flow`, the unit tests of src/ai, the CLI and studio suites touched, and, because tests/ and CMake change, `ctest --preset agent-ninja-product`
- [ ] T017 Ledger notes: uses MG-1128 unchanged; same file as MG-3985/MG-3988 (other functions); MG-4068 may take over the precheck

## Dependencies

T018 before T019 and T020, and those before T006. Phase 2 before 3 and 4; Phase 5 independent of 2-4. T004, T009, T012 are written red first.

## Parallel

Phase 5 [P] with Phases 3-4 (other files). T015 at any time.

## Strategy

MVP: Phases 2-3 (the paid half-answer is finished). Then the room check, then the Compose route.
