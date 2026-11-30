# Implementation Plan: MG-177 Provider resilience

**Branch**: `main` (spec dir `177-mg-177-provider-resilience`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/177-mg-177-provider-resilience/spec.md`

## Summary

Core (`include/midigenesis/ai/resilience.h`, `src/ai/resilience.cpp`, Qt-free):

- `FailureKind::ContextExhausted` ("context_exhausted", non-retryable) added to the MG-167 taxonomy.
- `RetryPolicy` (retryable kinds, bound 0..5, base/cap delay, deterministic jitter, seed, maximum
  single wait), `rateLimitOnlyPolicy()` (exact MG-176 behaviour), `resilientRetryPolicy()`
  (rate limited, overloaded, server error, timeout, network; 2 retries; 500 ms..8 s; jitter 0.2),
  `backoffDelayMs()` and `decideRetry()` (honours `retry-after`, `retryable=false` from
  `x-should-retry: false`, spend limits, maximum wait).
- `adviseFailure()`: title + remediation hint + retryable + user-action flag for every kind.
- `normalizeResponse()`: a successful-looking response stopped by `model_context_window_exceeded`
  becomes a `context_exhausted` failure; `looksLikeContextExhaustion()` keyword heuristic;
  `classifyHttpError()` for OpenAI-compatible error bodies.
- `sendWithVisibleFallback()`: local/offline fallback only, never after a cancellation, with a
  `FallbackNotice`.
- `BudgetedProvider` (MG-176) gains `setRetryPolicy()`; its single loop now asks `decideRetry()`;
  default policy = `rateLimitOnlyPolicy(limits)` so MG-176 behaviour and tests are unchanged.

Qt service layer: `parseMessagesError` maps user-set spend limits (400 "You have reached your
specified") to spend limit and context keywords to context exhausted; both adapters' `send()`
return `normalizeResponse(...)`; `OpenAiCompatibleProvider` parses `{"error":{...}}` bodies through
`classifyHttpError()` (also used by MG-178). The guarded transport is untouched.

## Technical Context

**Language/Version**: C++20, MSVC 2022 (/W4 /WX) | **Primary Dependencies**: none new
**Storage**: none | **Testing**: `tests/unit/test_resilience.cpp`, `tests/qt/test_resilience_http.cpp`, `core.provider_ops` step
**Target Platform**: Windows x64 | **Constraints**: core Qt-free; no real network; historical tests unchanged
**Scale/Scope**: 2 new core files, edits to provider.h/.cpp, budget.h/.cpp, claude.cpp, llm.cpp; 2 new test suites

## Constitution Check

| Principle | Check | Status |
|---|---|---|
| II Offline core | policy/advice/fallback in `mg_core`, no Qt/network | PASS |
| III Safe integrations | no hidden fallback (remote refused, notice visible), bounded retries, cancellation | PASS |
| IV/V Test-first, regressions | red log before `resilience.h`; MG-167/168/171/176 suites rerun | PASS |
| VII Logs without secrets | advice/messages carry codes and short excerpts only (existing redaction applies) | PASS |

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/ai/resilience.h   # NEW
src/ai/resilience.cpp                 # NEW
include/midigenesis/ai/provider.h     # + FailureKind::ContextExhausted
src/ai/provider.cpp                   # + name
include/midigenesis/ai/budget.h, src/ai/budget.cpp   # setRetryPolicy, loop uses decideRetry
src/qt/claude.cpp, src/qt/llm.cpp     # error mapping + normalizeResponse
tests/unit/test_resilience.cpp        # NEW
tests/qt/test_resilience_http.cpp     # NEW
tests/core_standalone/provider_ops_check.cpp  # + resilience step
docs/security/threat-register.json (T09 new implemented mitigation), threat-model.md, docs/guides/provider-operations.md
```

## Migration

`FailureKind` gains a value at the end (names stable; existing code paths unaffected).
`parseMessagesResponse` keeps its historical behaviour (MG-168 test); normalisation happens in `send()`.

## Fixtures and oracles

Failure table (status, body, headers -> kind, retryable) written in the test before code; backoff
oracle recomputed in the test from the documented formula with an independent splitmix64; mock
server request counts for retry bounds and fallback isolation.

## Negative tests

401/403/404/400/413/422 not retried; malformed/truncated/non-object JSON; refusal; context exhaustion
(stop reason, 400 message, OpenAI `context_length_exceeded`); spend limit 400 and 429; `x-should-retry:
false` on 500; retry-after above maximum; remote fallback refused (0 calls); cancelled -> no fallback.

## Research citations

S071 (errors and rate limits: status table, `x-should-retry`, `retry-after`, SDK backoff 0.5-8 s,
spend/ramp codes), S067 (stop reasons incl. `model_context_window_exceeded`, refusal), S078 (LM Studio
OpenAI-compatible endpoints). Verified 2026-11-30, see research.md.

## Gate

`test_resilience`, `test_resilience_http`, `core.provider_ops`, plus `test_budget`, `test_budget_http`,
`test_provider_contract`, `test_claude_messages`, `test_consent`, `test_llm_client`,
`test_provider_local`; Debug/Release builds; core-only build; `governance.threat_model` clean.

## Complexity Tracking

None.
