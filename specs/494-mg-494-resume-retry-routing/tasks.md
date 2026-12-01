# Tasks: MG-494 Resume/retry routing

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/resume-routing.md, quickstart.md
**Tests**: required (constitution V test-first; spec success criteria SC-001..SC-005)

## Phase 1: Setup

- [ ] T001 Merge main until include/midigenesis/workspace/retry_policy.h (MG-372) is present; resolve conflicts in the worktree only
- [ ] T002 Register sources S790..S794 in docs/research/sources.json and docs/research/source-register.md; notes in docs/round3/research/mg-494-resume-retry-routing.md

## Phase 2: Foundational (test-first scaffolding)

- [ ] T003 Write tests/core_standalone/resume_routing_check.cpp (Qt-free) against the contract API with a counting mock provider, a scripted three-turn tool loop fixture (read tool, analyze tool, propose-like state-changing tool) and the memory store; register `core.resume_routing_standalone` in tests/CMakeLists.txt (also in the core-only build)
- [ ] T004 Record the red phase (missing headers / failing build) in .autonomy/evidence/MG-494/red-phase.log
- [ ] T005 Add the journal hook interface `ai::ToolLoopJournal`, `ToolLoopOptions::journal` and the counters `providerCalls`, `replayedTurns`, `replayedToolResults` in include/midigenesis/ai/toolloop.h and src/ai/toolloop.cpp; without a journal the MG-174 behaviour is unchanged (tests/unit/test_tool_loop.cpp stays green)

## Phase 3: User Story 2 - interrupted tool loop resumes (P1)

**Independent test**: crash-point matrix in core.resume_routing_standalone; SQLite reopen in test_resume_routing_sqlite.

- [ ] T006 [US2] Implement ws::DurableToolLoop records (`toolloop.started|turn_dispatched|turn_answered|turn_failed|tool_started|tool_result|turn_resolved|finished`, subject = task id, payload "loop" 1..48 of [a-z0-9_-], content blobs of kind response, one transaction per record) in include/midigenesis/workspace/durable_tool_loop.h and src/workspace/durable_tool_loop.cpp
- [ ] T007 [US2] Implement replay of saved answers and tool results, the lost-result substitute for tools not safe to repeat, refusal `toolloop.decision_needed` for an unknown turn, `resolveUnknownTurn` (person only; billable retry needs acknowledgement: ws.toolloop.confirmation), `resent_after_unknown` marking, request-digest check (ws.toolloop.changed), integrity errors, read-only refusal, `loopStatus` and `openLoops` in src/workspace/durable_tool_loop.cpp
- [ ] T008 [US2] Tests: every interruption point (record limit 0..N) -> resumed calls = unanswered turns, final transcript equal to the uninterrupted run, lost state-changing tool not re-run, bound includes saved turns, finished loop replays with zero calls, abandon keeps charge; in tests/core_standalone/resume_routing_check.cpp
- [ ] T009 [P] [US2] SQLite reopen test tests/workspace_qt/test_resume_routing_sqlite.cpp (interrupted loop on a real file, close, reopen, resume, zero repeated calls; linked intent survives); register in tests/CMakeLists.txt

## Phase 4: User Story 4 - one charge, one retry owner (P1)

- [ ] T010 [US4] `PersistentBudgetProvider::reservationFor`, `adoptReservation` (refusals budget.adopt_state, budget.adopt_binding; single use) and `ws::recordLinkedIntent` (refused intent releases the reservation failed_unsent) in include/midigenesis/workspace/provider_budget.h, src/workspace/provider_budget.cpp
- [ ] T011 [US4] `RetryRunOptions::ledger` in include/midigenesis/workspace/retry_policy.h and src/workspace/retry_policy.cpp: each attempt (first and automatic retries) a linked intent adopted before dispatch
- [ ] T012 [US4] Factory: `RetryOwner`, `ProviderChainOptions::retryOwner`, `ChainRecord::retryOwner`, `factory.retry_owner`, `ProviderChain::adoptReservation` / `reservationFor` in include/midigenesis/qt/provider_factory.h, src/qt/provider_factory.cpp
- [ ] T013 [US4] Tests: linked totals equal (journal budgetUsage, ledger usage, accountedMicros) in core check; factory tests in tests/qt/test_provider_factory.cpp (durable owner one adapter call on 503, nested retries refused, adopted reservation through a full chain with runWithRetryPolicy)

## Phase 5: User Story 1 - nothing paid twice after crash (P1)

- [ ] T014 [US1] `orch::resumeOverview` (read-only: MG-341 pending decisions, MG-493 pending pauses, open loops) in include/midigenesis/orchestration/resume_routing.h, src/orchestration/resume_routing.cpp
- [ ] T015 [US1] Tests: journal crash points (never sent, dispatched, answered, receipt) -> overview lists each, zero sends, unknown retry refused without acknowledgement, send of never-sent = one call; in tests/core_standalone/resume_routing_check.cpp

## Phase 6: User Story 3 - switch and renewal (P2)

- [ ] T016 [US3] `orch::ResumeRouter::switchProvider` (person only, different valid profile, consent confirmation unless offline, refused while unknown request or loop turn is unresolved, via MG-360 reassign) in src/orchestration/resume_routing.cpp
- [ ] T017 [US3] `ProviderBudgetLedger::renewSession` (person only, new label, explicit limits, role budgets copied, `budget.renewed` event) in src/workspace/provider_budget.cpp
- [ ] T018 [US3] Tests for both, including refusals and "nothing sent", in tests/core_standalone/resume_routing_check.cpp

## Phase 7: Polish

- [ ] T019 Add new sources to CMake lists (src/CMakeLists.txt or equivalent core source list) and the core-only build
- [ ] T020 Release build + targeted ctest, core-only build + targeted ctest (-j 16); logs in .autonomy/evidence/MG-494/
- [ ] T021 Update docs/guides/provider-operations.md (resume routing section) and research notes; `python -I scripts/research_check.py`
- [ ] T022 Optional real validation (NOT performed; owner-pending): crash-resume against a real Claude or local Qwen endpoint after explicit owner approval

## Dependencies

T001 -> T003..T005 -> US2 (T006..T009) and US4 (T010..T013) in parallel -> US1 (T014..T015, uses open loops) -> US3 (T016..T018) -> Polish.

## Implementation strategy

MVP = US2 + US4 (the amended acceptance and the two lead gaps); US1 overview and US3 routing complete the feature.
