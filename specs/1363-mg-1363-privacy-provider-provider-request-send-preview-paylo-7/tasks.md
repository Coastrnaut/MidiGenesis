# Tasks: Verified stop at the tool-turn ceiling and a retained 429 (MG-1363)

**Input**: spec.md, plan.md, data-model.md, contracts/ceiling-verdict.md, research.md
**Tests**: requested by the ledger acceptance (planted faults).

**CTest regex**: `^backlog\.cap_0077\.|^core\.final_turn$|^core\.budget_deadline$|^core\.provider_budget_concurrency$`

**Planted faults** (each must make its test fail):
- PF-1 hidden model retry: a scripted provider layer under the loop that sends one request twice; expected `ceiling.hidden_call`.
- PF-2 reservation too small: reservedRequests = limit with the final turn authorized; expected `ceiling.over_reservation`.
- PF-3 replay after 429: a wrapper that resends the 429 request; expected 2 requests at the loopback, test fails.
- PF-4 rollover on 429: a planted trigger that calls `decideRollover` for a RateLimited failure; expected a rollover record, test fails.

## Phase 1: Setup

- [X] T001 Read `include/midigenesis/ai/toolloop.h:66-130`, `include/midigenesis/ai/budget.h:129-154,215-235`, `include/midigenesis/ai/resilience.h:19-50`, `src/ai/keys/budget.cpp:461-560`, `src/ai/keys/key_ring.cpp:434-490` and `tests/core_standalone/final_turn_check.cpp` to confirm the line references of plan.md.

## Phase 2: Foundational

- [X] T002 Add `bool holdNextAfterRateLimit = false;` to `RetryPolicy` in `include/midigenesis/ai/resilience.h` ("default false"; `validateRetryPolicy` unchanged).
- [X] T003 Add `std::int64_t armWaitMs = -1;` to `AttemptRecord` in `include/midigenesis/ai/budget.h` ("-1 = not set") and `std::int64_t holdUntilMs_ = -1;` to `BudgetedProvider`.

## Phase 3: User Story 1 - ceiling verdict (P1) MVP

**Independent test**: scripted always-tool provider under a counting layer; three ceiling cases plus PF-1, PF-2.

- [x] T004 [US1] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: backlog.cap_0077.ac01 no. 655 Passed) Write the ceiling cases and PF-1/PF-2 in `tests/core_standalone/final_turn_check.cpp` as a new mode `ceiling`. Layer order: `runToolLoop` -> (PF-1 only: a retry layer that sends each request twice) -> counting transport -> scripted provider, so the counter sees every request the loop cannot (authorized: calls = limit + 1, text-only answer; not authorized: calls = limit, finalTurn NotSent; tool on the final turn: Invalid, no tool runs; plan over the share refused by `planPrecheckGate` with 0 sends).
- [X] T005 [US1] Create `include/midigenesis/ai/ceiling_verdict.h` with `CeilingVerdict` and `verifyCeiling(const ToolLoopResult&, const ToolLoopOptions&, int transportCalls, int reservedRequests)` per contracts/ceiling-verdict.md (reasons `ceiling.hidden_call`, `ceiling.over_reservation`, `ceiling.final_not_text`, `ceiling.no_declared_stop`; pass iff no reason).
- [X] T006 [US1] Implement `src/ai/provider/ceiling_verdict.cpp` (pure, no I/O; picked up by the `src/CMakeLists.txt` glob).
- [X] T007 [US1] Register `backlog.cap_0077.ac01_ceiling_verdict` running `mg_core_tests final_turn_check ceiling` with PASS_REGULAR_EXPRESSION "final_turn_check: OK" in `tests/core/CMakeLists.txt` next to `core.final_turn`.

## Phase 4: User Story 2 - retained 429 with arm wait (P2)

**Independent test**: loopback provider returning 429 retry-after 1500, fake `BudgetClock`, policy maxRetries 0 + hold; PF-3, PF-4.

- [x] T008 [US2] (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: backlog.cap_0077.ac02 no. 1267 Passed) Write mode `rate_limit_arm_wait` in `tests/core_standalone/budget_limits_check.cpp`: 1 request seen; attempt sent with failure http.429 and `armWaitMs` 1500; ledger text contains ` arm_wait=1500`; the next send waits until clock = 429 time + 1500 and records `waitBeforeMs` 1500; without the hold option the next send has `waitBeforeMs` 0 and no `arm_wait` text (old behaviour); a 429 with no header records 0; cancellation during the hold sends nothing; key-ring rollover log empty and `classOf(FailureKind::RateLimited)` is RefusedByProvider; PF-3 and PF-4. The default-policy resend (spec US2 scenario 2) stays guarded by the existing `retry_policy_check` and `core.provider_budget_concurrency`.
- [X] T009 [US2] In `src/ai/keys/budget.cpp` `BudgetedProvider::send`: when `decideRetry` does not retry, the failure is RateLimited and `policy.holdNextAfterRateLimit`, set the last attempt's `armWaitMs = max(0, retryAfterMs)` and `holdUntilMs_ = clock_.nowMs() + armWaitMs`.
- [X] T010 [US2] In `BudgetedProvider::pace` (`src/ai/keys/budget.cpp:461`), before the requests-per-minute check, sleep on `clock_` until `holdUntilMs_` (cancellable, same `budget.cancelled` message pattern), add it to `*waited`, then clear `holdUntilMs_`.
- [X] T011 [US2] Append ` arm_wait=<ms>` to the attempt line of the ledger summary (`budget.cpp:225-230`) only when `armWaitMs >= 0`.
- [X] T012 [US2] Register `backlog.cap_0077.ac02_rate_limit_arm_wait` running `mg_core_tests budget_limits_check rate_limit_arm_wait` in `tests/orchestration/CMakeLists.txt` next to `core.budget_deadline`.

## Phase 5: Polish

- [x] T013 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d; note: the planted faults are inside the two tests now, the first ones were run red on 12-25 (group22 logs); gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 655, 1267 Passed) Build `agent-ninja-release` through the build token and run the CTest regex above through the test token; all pass and each planted fault fails its check when enabled.
- [x] T014 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d: commits 2dadc548f3 and 7484c39acb touch only budget, ceiling_verdict, resilience and tests; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: governance.qt_free_core no. 3655 Passed) Confirm `git diff` touches no stored format, no src/gui and no metric registry; mg_core links no Qt.

## Dependencies

T001 → T002, T003 → US1 (T004 → T005 → T006 → T007) and US2 (T008 → T009 → T010 → T011 → T012) → T013 → T014. US1 and US2 are independent after Phase 2.

## Parallel

T004 and T008 are in different files and can be written together; T005/T006 and T009-T011 likewise.

## Strategy

MVP is US1. Total 14 tasks (US1 4, US2 5). About 2.5 h; no split proposed.

## Phase 6: Convergence

**Not built as a product feature (lead, 2026-12-25)**: the verdict and the hold have no product caller. The caller is
**MG-4822**; MG-1363 is not recorded before that one is built.

- [ ] T015 Record that the verdict and the hold are library-only: no command, studio action or MCP tool calls `verifyCeiling` or `holdNextAfterRateLimit`, per FR-001, FR-003 and FR-004 (partial)
- [x] T016 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d: ceiling_verdict.cpp:15-19, budget.cpp:390; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 655, 1267 Passed) Keep the hold when its wait is cancelled (src/ai/keys/budget.cpp), with a third send in the test, per FR-004 (partial)
- [x] T017 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d: ceiling_verdict.cpp:15-19, budget.cpp:390; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 655, 1267 Passed) Refuse a hold that ends after the session time limit (`budget.pace`) before the wait starts, per FR-004 (partial)
- [x] T018 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d: ceiling_verdict.cpp:15-19, budget.cpp:390; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 655, 1267 Passed) Make `verifyCeiling` fail when the transport count is below the loop count and when an authorized final turn ended Refused or NotSent (`ceiling.missing_call`, `ceiling.final_not_answered`), per FR-001 (partial)
- [x] T019 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d: ceiling_verdict.cpp:15-19, budget.cpp:390; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 655, 1267 Passed) Tell a 429 without a retry-after header apart from a retry-after of 0 in the ledger text, per FR-003 (partial)
- [x] T020 (independent reader: yes, C:/GIT/MidiGenesis-tmp/closeout/reads-nightB2.md, sha256 0a2ccb7c42, read at cd0451833d; gate 32 log C:/GIT/MidiGenesis-tmp/evidence-backup-g32/test-product.log: nos. 655, 1267 Passed) Put the planted faults into the tests: a layer that really sends twice, a replay after the 429 and a rollover on the 429, per SC-002 (partial)
