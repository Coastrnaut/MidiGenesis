# Tasks: MG-177 Provider resilience

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/resilience-api.md, quickstart.md
**Tests**: required (constitution §V): written and seen failing before `resilience.h` exists.

## Phase 1: Setup

- [X] T001 Create `.autonomy/evidence/MG-177/` for the red-phase log and feature-check evidence

## Phase 2: Foundational tests (red first)

- [X] T002 [P] Write `tests/unit/test_resilience.cpp`: backoff oracle (independent splitmix64 in the test; delay(n) = min(cap, base*2^n) * (1 - jitter*u_n), defaults base 500, cap 8000, jitter 0.2, seed 0x4D47; never above cap) (FR-005, FR-005a, SC-002); `decideRetry` matrix (retry-after wins; `retryable=false` not retried; spend limit, authentication, permission, invalid request, refusal, malformed, context exhausted never retried; bound "0..5"; wait above `maxRetryWaitMs` not retried) (FR-006, FR-007); `validateRetryPolicy` rejects maxRetries 6, jitter 1.5, cap < base; `adviseFailure` non-empty title/remediation for every kind, key hint for authentication, no secret/prompt text (FR-002); `normalizeResponse` turns a `model_context_window_exceeded` success into `context_exhausted` (FR-001); `looksLikeContextExhaustion` keywords; `classifyHttpError` table (401/403/404/400/413/429/500/502/503/504/529, `context_length_exceeded`, spend-limit prefix, `shouldRetry=false`) (FR-003, FR-004); BudgetedProvider + resilient policy + fake clock: 529, 503, 200 -> 3 calls with waits backoff(0), backoff(1); always 529 -> 3 calls; default policy keeps MG-176 behaviour (529 -> 1 call) (FR-006, SC-004); `sendWithVisibleFallback`: remote fallback 0 calls + `remote_fallback_refused`, local fallback answers with notice text naming the primary kind, cancelled primary -> no fallback (FR-008, SC-003)
- [X] T003 [P] Write `tests/qt/test_resilience_http.cpp`: failure table against 127.0.0.1 `MockHttpServer` for `ClaudeMessagesProvider` and `OpenAiCompatibleProvider` (fake key, LocalOnly): 401, 403, 404, 400, 413, 429, 500, 502, 503, 504, 529, user spend limit 400, context exhaustion (Claude 400 "prompt is too long", Claude stop reason, OpenAI `context_length_exceeded`), refusal (Claude), invalid JSON, truncated JSON, wrong shape, plain-text error body, `x-should-retry: false` on 500 -> kind + retryable (SC-001); resilient retry end-to-end through `BudgetedProvider` (scripted 529, 503, 200 -> 3 requests; 401 -> 1 request) (SC-004); remote OpenAI-compatible fallback (https host, approved-remote policy) refused before any connection (SC-003)
- [X] T004 [P] Append a resilience step to `tests/core_standalone/provider_ops_check.cpp` (backoff bound, decideRetry for 401 vs 529, remote fallback refused)
- [X] T005 Build Debug and record the failing output to `.autonomy/evidence/MG-177/red-phase-build.log`

## Phase 3: User Story 1 - Typed failures (P1) MVP

- [X] T006 [US1] Add `FailureKind::ContextExhausted` ("context_exhausted") to `include/midigenesis/ai/provider.h` / `src/ai/provider.cpp` (FR-001)
- [X] T007 [US1] Create `include/midigenesis/ai/resilience.h` / `src/ai/resilience.cpp`: `adviseFailure`, `looksLikeContextExhaustion`, `normalizeResponse`, `classifyHttpError` (FR-001..FR-004)
- [X] T008 [US1] `src/qt/claude.cpp`: spend-limit prefix and context keywords in `parseMessagesError`; `send()` returns `normalizeResponse(...)`; `parseMessagesResponse` unchanged (FR-003, FR-004)
- [X] T009 [US1] `src/qt/llm.cpp`: parse `{"error":{"message","type","code"}}` via `classifyHttpError` (honour `retry-after`, `x-should-retry`), `normalizeResponse` on success (FR-003)

## Phase 4: User Story 2 - Bounded backoff (P1)

- [X] T010 [US2] `RetryPolicy`, `resilientRetryPolicy`, `rateLimitOnlyPolicy`, `validateRetryPolicy`, `backoffDelayMs`, `decideRetry` in `src/ai/resilience.cpp` (maxRetries "0..5", jitter "0..1", base "0..60 000", cap ">= base, <= 3 600 000") (FR-005, FR-005a, FR-007)
- [X] T011 [US2] `BudgetedProvider::setRetryPolicy`; the MG-176 loop calls `decideRetry`; default `rateLimitOnlyPolicy(limits.maxRateLimitRetries, limits.maxRetryWaitMs)`; MG-176 messages preserved (FR-006)

## Phase 5: User Story 3 - No silent remote fallback (P1)

- [X] T012 [US3] `sendWithVisibleFallback` + `FallbackNotice` in `src/ai/resilience.cpp` (remote refused before sending, no fallback after cancellation, notice text) (FR-008)

## Phase 6: Polish

- [X] T013 Add an implemented T09 mitigation in `docs/security/threat-register.json` ("visible local-only fallback after typed failures") citing `test_resilience` and `test_resilience_http` slots; `python scripts/threat_check.py --write`; clean
- [X] T014 [P] Docs: resilience section in `docs/guides/provider-operations.md` (failure table, hints, backoff, fallback)
- [X] T015 Feature check: Debug + Release builds, Release ctest of the gate set, core-only build + `core.provider_ops`; save `.autonomy/evidence/MG-177/feature-check.log`
- [X] T016 Commit `feat(mg-177): ...`

## Dependencies

T001 -> T002..T004 -> T005 (red) -> T006 -> T007 -> T008, T009 -> T010 -> T011 -> T012 -> T013, T014 -> T015 -> T016.

## Parallel example

T002, T003, T004 touch different files. T008 (claude.cpp) and T009 (llm.cpp) can proceed together after T007.

## Implementation Strategy

MVP = US1 typed failures. US2 adds bounded backoff inside the existing budget loop; US3 makes the
fallback visible and local-only.

## Phase 7: Convergence

- [X] T017 Make `decideRetry` take the wait already spent in the current call and refuse a retry whose wait would push the call's cumulative wait above `maxRetryWaitMs`; the budget loop passes its running total; add `test_resilience::cumulativeWaitIsBounded` per spec Edge Cases (partial)
- [X] T018 Add a Claude 429 `rate_limit_error` + `error.details.error_code: ramp_limit_exceeded` row (`retry-after: 1`) expecting `rate_limited`, retryable, retry-after 1000 ms to `test_resilience_http::claudeFailureTable` per spec Edge Cases (partial)

## Follow-up: owner resend rule (fix 2026-12-03, paper/code mismatch item 2)

- [X] T019 Follow-up note (spec.md/plan.md left unchanged): only rate limits are resent automatically. `isAutoResendable` holds for `rate_limited` only; `resilientRetryPolicy()` retries rate limits only; `validateRetryPolicy` refuses overload, server error, timeout and network kinds (`retry.invalid_policy`) and `decideRetry` never resends them even for a caller-built policy. Tests: test_resilience::uncertainOutcomesAreNeverResent, test_resilience::policyValidation, test_resilience_http::resilientRetryEndToEnd, core.provider_ops
