# Implementation Plan: MG-176 Cost and rate budget

**Branch**: `main` (spec dir `176-mg-176-cost-and-rate-budget`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/176-mg-176-cost-and-rate-budget/spec.md`

## Summary

Qt-free budget layer in the composition core's AI module (`include/midigenesis/ai/budget.h`,
`src/ai/budget.cpp`): `PriceTable` of user-entered per-million-token prices (no shipped figures),
`estimateCost()` returning a known amount or a labeled "unknown", `BudgetLimits`, an append-only
`BudgetLedger` (one `AttemptRecord` per attempt, totals), a `BudgetClock` abstraction (steady clock in
production, fake clock in tests) and `BudgetedProvider`, an MG-167 `ModelProvider` decorator that:

1. preflights every attempt (first try and each retry) against the worst case (request count + 1,
   input upper estimate, `maxTokens` output, cost of both, elapsed time) and asks an optional
   `OverCapApprover` per crossed dimension, failing closed without one (`limit_exceeded`,
   `budget.<dimension>`);
2. applies the optional requests-per-minute pace (cancellable wait or `budget.pace` refusal);
3. sends once through the inner provider and records the attempt (sent or not, usage reported or
   worst case, cost known or unknown, failure code);
4. retries only a retryable `rate_limited` failure, at most `maxRateLimitRetries` times (default 2,
   max 5), only when the requested `retry-after` fits `maxRetryWaitMs`; spend limits and
   `x-should-retry: false` (already mapped to `retryable=false` by the MG-168 adapter) are never
   retried. Each retry goes back to step 1, so no retry is hidden or bypasses a limit.

The single guarded transport (`guardedPostJson`) and the adapters are unchanged; the decorator wraps
any provider. A Qt-free check (`core.provider_ops`) proves the budget in the core-only build; QtTest
suites cover logic (`test_budget`) and the HTTP 429 paths through the real Claude adapter against a
127.0.0.1 mock (`test_budget_http`). Threat T12 mitigation 2 flips to implemented.

## Technical Context

**Language/Version**: C++20, MSVC 2022 (/W4 /WX) | **Primary Dependencies**: none new (core: std only; tests: QtTest, QtNetwork for the mock server)
**Storage**: in-memory ledger per session (persistence is MG-180) | **Testing**: `tests/unit/test_budget.cpp`, `tests/qt/test_budget_http.cpp`, `tests/core_standalone/provider_ops_check.cpp`
**Target Platform**: Windows x64 | **Project Type**: desktop app + core library
**Performance Goals**: preflight O(1) per attempt; cancel during wait < 100 ms (10 ms sleep slices)
**Constraints**: core Qt/network-free; no real network; no shipped prices or model ids; fail closed
**Scale/Scope**: 2 new source files, 3 new test sources, mock server queue extension, threat register, guide doc

## Constitution Check

| Principle | Check | Status |
|---|---|---|
| I Native toolchain | C++20/MSVC/CMake presets only | PASS |
| II Offline core | budget is pure C++ in `mg_core` (`src/ai`), no Qt, no I/O | PASS |
| III Safe integrations | rate/cost budgets, cancellation, no hidden retry/fallback (mandatory list) | PASS |
| V Test-first | red build recorded before `budget.h` exists | PASS |
| VI Honest claims | costs are user-price estimates, unknown labeled, mocks never real | PASS |
| VII Privacy | ledger holds counts and codes only, no prompt text or keys | PASS |

Post-design re-check: PASS (no violations, no complexity entries).

## Project Structure

### Documentation (this feature)

```text
specs/176-mg-176-cost-and-rate-budget/
  plan.md, research.md, data-model.md, quickstart.md, contracts/budget-api.md, tasks.md, checklists/
```

### Source Code (repository root)

```text
include/midigenesis/ai/budget.h          # NEW (core)
src/ai/budget.cpp                        # NEW (core)
tests/unit/test_budget.cpp               # NEW QtTest over core (scripted provider, fake clock)
tests/qt/test_budget_http.cpp            # NEW Claude adapter + 127.0.0.1 mock, 429 paths
tests/core_standalone/provider_ops_check.cpp  # NEW Qt-free check, CTest core.provider_ops
tests/support/mock_http_server.h         # EXTEND: optional scripted reply queue (additive)
tests/CMakeLists.txt                     # add core.provider_ops
docs/security/threat-register.json, docs/security/threat-model.md (regenerated)
docs/guides/provider-operations.md       # NEW user guide section: budgets
```

**Structure Decision**: budget logic is provider-agnostic and Qt-free, so it lives in `mg_core`
(`src/ai` is a core module); only the HTTP proof needs the Qt service layer.

## Migration

None. New API; existing providers and fixtures unchanged. The mock server extension is additive
(default behaviour unchanged when the queue is empty).

## Fixtures and oracles

- Cost oracle: hand-computed `(in*pin + out*pout + cw*pcw + cr*pcr) / 1e6` with user-entered test prices (3.00/15.00 per MTok are arbitrary test numbers, not provider prices).
- Retry oracle: server request counter (`MockHttpServer::requests.size()`) vs ledger attempts.
- Clock oracle: fake clock (`nowMs`, `sleepMs` advance) for pace and duration.

## Negative tests

no approver -> refused, 0 extra requests; approver says no -> refused; worst-case output > limit;
duration elapsed; unknown price with cost limit -> approval needed; negative/NaN prices rejected;
invalid limits rejected; always-429 -> exactly 3 requests; spend-limit 429 and `x-should-retry: false`
-> exactly 1; `retry-after` above maximum wait -> 1; request limit 1 + 429 -> no retry; cancel during
wait -> cancelled < 100 ms, no further request.

## Research citations

S071 (Errors; Rate limits: 429 `rate_limit_error`, `retry-after`, spend cap 429 without
`retry-after`, `enforced_spend_limit_reached`), S074 (Pricing: prices per million tokens by model and
token kind; prices change, therefore user-entered). Re-verified 2026-11-30, see research.md.

## Gate

`test_budget`, `test_budget_http`, `core.provider_ops` (also in the core-only preset), historical
provider suites (`test_provider_contract`, `test_claude_messages`, `test_consent`), native Debug and
Release builds, `governance.threat_model` clean with T12 updated.

## Complexity Tracking

None.
