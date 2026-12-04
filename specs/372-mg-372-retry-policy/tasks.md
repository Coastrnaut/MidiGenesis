# Tasks: MG-372 Retry policy

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/retry-policy.md, quickstart.md
**Tests**: required (test-first; the spec's acceptance is mock timeout/429/5xx and persisted accounting tests).

## Phase 1: Setup

- [X] T001 Add `retry_policy.cpp` to the mg_core source list in src/CMakeLists.txt and register `core.retry_policy_standalone` (tests/CMakeLists.txt, every preset) and `test_retry_policy_sqlite` (mg_workspace_qt block)
- [X] T002 Create the header skeleton include/midigenesis/workspace/retry_policy.h exactly as in contracts/retry-policy.md (declarations only) so the tests compile in the red phase

## Phase 2: Foundational (tests first)

- [X] T003 Write the shared scenario tests/core_standalone/retry_policy_scenario.h: world setup (workspace, session, task), a scripted mock `mg::ai::ModelProvider` returning a queue of `ProviderFailure`s or a success and counting `send` calls, and `open`/`restart` callbacks
- [X] T004 [P] Write tests/core_standalone/retry_policy_check.cpp: classification matrix of data-model.md (every failure kind; 500/502/503/408 transient; 504 ambiguous; 529/429/402/spend pause; `x-should-retry: false` permanent; `net.dns_failed` transient and proven unsent; `provider.stream_idle` incomplete); limits validation `1 <= A <= H <= 10` (`ws.retry.limits`); `decideRetryAction` table; then runs the scenario on the memory store
- [X] T005 [P] Write tests/workspace_qt/test_retry_policy_sqlite.cpp running the same scenario on a real SQLite file with close and reopen as restart
- [X] T006 Build and record the red phase log in .autonomy/evidence/MG-372/red-phase.log

## Phase 3: User Story 1 - bounded transient retries (P1)

**Independent test**: 503, 503, success -> 3 sends, 3 linked attempts numbered 1..3.

- [X] T007 [US1] Implement `classifyFailure`, `decideRetryAction`, `validateRetryLimits`, names in src/workspace/retry_policy.cpp
- [X] T008 [US1] Implement `RetryPolicy::chain` / `attemptNumber` (walk `retry_of`, at most `kMaxAttemptsLimit + 1` steps, `ws.retry.chain` on a longer/cyclic chain, `ws.retry.not_found`)
- [X] T009 [US1] Implement `RetryPolicy::onFailure` decision transaction (attempt dispatched -> failed/uncertain/cancelled; response state; usage known 0 when proven unsent; task status per data-model.md; `attempt.retry_decision` event) and the successor intent via `RequestJournal::recordIntent` (`retryOf`), budget refusal -> `BudgetRefused` + `attempt.retry_refused` + task failed
- [X] T010 [US1] Implement `runWithRetryPolicy` (intent -> dispatch -> send; counts sends; never sleeps)
- [X] T011 [US1] Scenario: 503,503,ok; 500 forever (3 sends, exhausted, task failed); budget for only two reservations (third intent refused); DNS failure counts 0

## Phase 4: User Story 2 - ambiguous outcomes need the person (P1)

- [X] T012 [US2] Scenario: client timeout after send and 504 -> 1 send, attempt uncertain, task uncertain, one MG-341 pending decision; stream cut -> response_incomplete
- [X] T013 [US2] Implement `explicitRetry` (person only `ws.retry.not_permitted`; latest of chain else `ws.retry.fork`; `ws.retry.exhausted` at H; failed -> linked intent; uncertain/incomplete -> `RequestJournal::resolve(Retry)` with acknowledgement; `ws.retry.state` otherwise)
- [X] T014 [US2] Scenario: billable retry without acknowledgement refused (`ws.journal.confirmation`), with acknowledgement attempt 2; non-billable needs none; still not automatic

## Phase 5: User Story 3 - pauses (P1)

- [X] T015 [US3] Scenario: 429 with retry-after, 529, spend limit -> 1 send each, action pause with the MG-493 reason and choices, task interrupted, retry-after reported only
- [X] T016 [US3] Implement `retryAfterPause` (person only; ledger attempt must be reserved; `providerAttempt` link; `retryOf` paused) and a scenario with an MG-485 ledger attempt reserved through `ProviderBudgetLedger`

## Phase 6: User Story 4 - permanent and cancelled (P2)

- [X] T017 [US4] Scenario: 401, 400, malformed response, context exhausted -> fail, 1 send; cancellation -> stop, attempt cancelled; failure on a non-dispatched attempt -> `ws.retry.state`, nothing changed; read-only store refused

## Phase 7: User Story 5 - persistence and accounting (P1)

- [X] T018 [US5] Scenario: after the mixed run, restart; compare chains, attempt numbers, states, pending decisions and `RequestJournal::budgetUsage` totals with the values before restart; event payloads contain no prompt text; no send during reopen (mock send count unchanged)

## Phase 8: Polish

- [X] T019 [P] Research note docs/round3/research/mg-372-retry-policy.md and sources S740-S742 in docs/research/sources.json, docs/research/source-register.md and the research-review inventory
- [X] T020 Release build, targeted ctest (`retry_policy|workspace_inflight|workspace_intent|workspace_budget_link|failover_policy|budget_link_sqlite`, the MG-177/341/493 regressions), Qt-free core build and core ctest; logs in .autonomy/evidence/MG-372/ (Debug build left to the lead gate per owner rule)
- [X] T021 Commit the feature set

## Dependencies

Setup -> Foundational -> US1 (core functions) -> US2/US3/US4 (use onFailure) -> US5 -> Polish. T004/T005 parallel.

## Implementation strategy

MVP = US1 (classification + bounded chain). All stories ship together in one commit set because the scenario file is
shared.

## Phase 9: Convergence

- [X] T022 Add a scenario in tests/core_standalone/retry_policy_scenario.h where the journal save tracker reports a persistence failure: a transient failure is recorded, the automatic successor intent is refused (ws.journal.persistence recorded in attempt.retry_refused), the task ends failed and no further send happens per Spec Edge Cases / FR-011 (partial)

## Phase 10: Convergence (after merging MG-367..371)

- [X] T023 Leave session-owned task status to the MG-359 lifecycle (RetryPolicy::setKeepTaskStatus, forwarded to ResolveOptions::keepTaskStatus) and stop runWithRetryPolicy before any dispatch refused by MG-370 admission or MG-371 cancellation (RetryRunOptions admit / stop) per FR-008, FR-012 and the MG-370/MG-371 integration (partial)

## Follow-up: owner resend rule (fix 2026-12-03, paper/code mismatch item 2)

- [X] T024 Follow-up note (spec.md/plan.md left unchanged to keep the gated evidence): owner rule "automatic resend only for rate limits; uncertain outcomes are held for the person". classifyFailure now puts 500/502/503 and 408 in the ambiguous class (one send, attempt uncertain, MG-341 decision, explicit retry with duplicate-charge acknowledgement); only a host-name lookup failure (proven unsent) stays transient and is retried automatically. The spec's FR text that lists 500/502/503/408 as transient is superseded by this note. Tests: core.retry_policy_standalone, core.resume_routing_standalone, test_retry_policy_sqlite, test_provider_factory; red log .autonomy/evidence/MG-372/fix-provider-policy-red.log
