# Tasks: MG-176 Cost and rate budget

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/budget-api.md, quickstart.md
**Tests**: required (constitution Â§V): written and seen failing before `budget.h` exists.

## Phase 1: Setup

- [X] T001 Create `.autonomy/evidence/MG-176/` for the red-phase log and feature-check evidence

## Phase 2: Foundational tests (red first)

- [X] T002 [P] Extend `tests/support/mock_http_server.h` with an optional scripted reply queue (`struct Reply {int status; QByteArray reason, body, extraHeaders;}`, `QList<Reply> script`; each complete request pops the front, empty queue -> existing fixed reply) without changing default behaviour
- [X] T003 [P] Write `tests/unit/test_budget.cpp` over `ScriptedModelProvider` and a fake `BudgetClock`: price validation ("finite, >= 0", negative/NaN rejected `budget.price_invalid`); cost oracle 1000 in / 2000 out at 3.00/15.00 per MTok = 0.033 (|diff| < 1e-9, SC-005); unknown price labeled "unknown (no price configured for model ...)" never 0 (FR-005, SC-004); cache tokens without cache prices -> unknown; request limit 2 -> third refused `budget.requests`, 2 inner calls (FR-002, SC-001); output limit 500 vs maxTokens 1000 refused before sending; approver sees dimension/limit/used/worst case, approval covers one attempt (FR-003); approver says no -> refused; cost limit + unknown price -> approval with reason "cost unknown" (FR-002a); unreported usage charged at worst case labeled "usage not reported" (FR-006); duration elapsed -> `budget.duration`; pace 2/min delays third request to t=60 s, pace wait longer than remaining duration -> `budget.pace` (FR-009); rate-limited scripted failures: bound 2 -> 3 inner calls / 3 attempts (SC-002), non-retryable -> 1, spend limit -> 1, retry-after above maximum -> 1 with message (FR-007); `validateLimits` rejects `maxRateLimitRetries` 6 ("0..5") and negative values; ledger never holds prompt text
- [X] T004 [P] Write `tests/qt/test_budget_http.cpp`: `ClaudeMessagesProvider` (LocalOnly network, loopback mock, fake key, consent true) wrapped by `BudgetedProvider`: always-429 `retry-after: 0` -> exactly 3 server requests and 3 ledger attempts, failure `rate_limited` mentioning "retries: 2 of max 2" (SC-002); 429 then 200 -> 2 requests, ok; spend-limit 429 (`enforced_spend_limit_reached`, no retry-after) -> 1 (SC-003); `x-should-retry: false` -> 1 (SC-003); `retry-after: 120` with max wait 60 s -> 1; request limit 1 + 429 -> 1; cancel during a 5 s retry wait (QTimer 50 ms) -> cancelled within 100 ms of the cancel, 1 request (FR-008, SC-006)
- [X] T005 [P] Write `tests/core_standalone/provider_ops_check.cpp` (Qt-free; prints `provider_ops_check: OK`) covering cost oracle, unknown label, request-limit fail-closed and bounded rate-limit retry with a scripted provider; register `core.provider_ops` in `tests/CMakeLists.txt` outside the Qt block with PASS_REGULAR_EXPRESSION
- [X] T006 Build Debug and record the failing output to `.autonomy/evidence/MG-176/red-phase-build.log`

## Phase 3: User Story 1 - Never exceed limits without asking (P1) MVP

- [X] T007 [US1] Create `include/midigenesis/ai/budget.h` per contracts/budget-api.md (`BudgetLimits` defaults: maxRequests 0, token limits 0, maxCost 0, maxDurationMs 0, maxRateLimitRetries 2 "0..5", maxRetryWaitMs 60000 "0..3 600 000", requestsPerMinute 0) and `src/ai/budget.cpp`: `validateLimits`, `estimateInputTokensUpperBound` (ceil(chars/2) + 16 per turn incl. system and serialized tools/schema), `BudgetDimension` names, `OverCapRequest`, `BudgetedProvider` preflight over all dimensions with per-dimension approval and fail-closed refusal `budget.<dimension>` (FR-001, FR-002, FR-002a, FR-003, FR-010)

## Phase 4: User Story 2 - Usage and estimated cost (P1)

- [X] T008 [US2] `ModelPrice`/`PriceTable` (validation "finite, >= 0", exact model match), `estimateCost`, `formatCost`, `BudgetLedger` (`AttemptRecord`, `BudgetTotals`, `summary()`), charging rules of research R4 (FR-004, FR-005, FR-006)

## Phase 5: User Story 3 - Bounded, visible rate-limit retries (P1)

- [X] T009 [US3] Retry loop in `BudgetedProvider::send`: only `rate_limited` + `retryable`, bound `maxRateLimitRetries`, wait `retryAfterMs` (else 1000 ms) when <= `maxRetryWaitMs`, each retry re-preflighted and recorded; failure message notes retries or the not-retried reason; cancellation via `BudgetClock::sleepMs` (FR-007, FR-008)

## Phase 6: User Story 4 - Requests-per-minute pace (P3)

- [X] T010 [US4] Pace window (deque of send times) with cancellable wait, refusal `budget.pace` when the wait exceeds remaining session time; `steadyBudgetClock()` with 10 ms slices (FR-008, FR-009)

## Phase 7: Polish

- [X] T011 Flip T12 "Token, cost and rate budgets" in `docs/security/threat-register.json` to implemented citing `test_budget::*`, `test_budget_http::*` slots and `core.provider_ops`; run `python scripts/threat_check.py --write`; threat check clean (FR-011)
- [X] T012 [P] Docs: create `docs/guides/provider-operations.md` with the budget section (limits, approvals, unknown prices, retries, where to find prices; no figures)
- [X] T013 Run Release `test_budget`, `test_budget_http`, `core.provider_ops`, `test_provider_contract`, `test_claude_messages`, `test_consent`, `governance.threat_model`; core-only build + `core.provider_ops`; save to `.autonomy/evidence/MG-176/feature-check.log`
- [X] T014 Commit `feat(mg-176): ...` with spec artifacts and evidence

## Dependencies

T001 -> T002..T005 (parallel) -> T006 (red) -> T007 -> T008 -> T009 -> T010 -> T011, T012 -> T013 -> T014.

## Parallel example

T002, T003, T004 and T005 are different files and can be written together.

## Implementation Strategy

MVP = US1 (fail-closed preflight). US2 adds the ledger and labeled cost, US3 the bounded visible
retries required by the acceptance, US4 the optional pace.

## Phase 8: Convergence

- [X] T015 Add `BudgetedProvider::setDefaultModel(std::string)` and price an attempt by `req.model`, else the default model, else the last model the provider reported in this session (adapters such as Claude take the model from their configuration, not the request); add `test_budget::defaultModelPricesAdapterRequests` per FR-005, FR-002a (partial)
