# Implementation Plan: Pace provider calls from the rate-limit headers (MG-1369)

**Branch**: `feat/spec-ahead-7` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

The two per-call HTTP adapters (Claude `src/qt/claude.cpp`, compatible `OpenAiCompatibleProvider` in `src/qt/llm.cpp`; the batch route is out of scope) read the provider's rate-limit headers into a new optional field on the response. The budget
layer (`BudgetedProvider`) keeps the last reading and, when the new limit `paceFromHeaders` is on, waits before a
send until the window resets whenever 0 requests remain or the remaining tokens are below the call's worst case.
Each wait goes on the attempt record with its source. With the option on, a 429 is never retried. Everything is
off by default and unchanged when off.

## Built 2026-12-31 on top of main

- Main had no reading of these headers. The parser and the tests come from a7ab81dd00, e6ee68ba8f and eca7ef2f0c; the budget part is
  written new, because MG-1363 and MG-4822 changed the send loop since, and because a reading now belongs to a place, not to a layer.
- The wait uses MG-4822's display (`waitBeforeSendMs`), so every page that shows a wait shows this one. Its words say "after too many
  requests"; that is not exact for a wait before any 429 and is named in the report (new words need the owner).
- Way in for the person: the box in the Provider Studio, `StudioProviderPrefs::paceFromHeaders` -> `budgetLimitsFor`; a kept
  connection is replaced when it changes (`spendSafetyKey`, `verbApiLimitsKey`).

## Technical Context

**Language**: C++20. The pacing logic is in mg_core (`src/ai/keys/budget.cpp`, Qt-free). Header reading is in the Qt
adapters (`src/qt/claude.cpp`, `src/qt/llm.cpp`), with the parsing itself in a new Qt-free helper.
**Code read** (all opened):
- `include/midigenesis/ai/budget.h:95-106` `BudgetLimits` (`requestsPerMinute`, `maxRetryWaitMs`,
  `maxRateLimitRetries`), `:129-135` `BudgetClock`, `:138-154` `AttemptRecord` (`waitBeforeMs`), `:239` ctor.
- `src/ai/keys/budget.cpp:120-135` `stricterLimits`/`validateLimits`, `:461-474` `pace()`, `:515-555` `sendOnce`
  (pace before send, retry loop through `decideRetry`), `:85-100` `estimateInputTokensUpperBound` and
  `preflightEstimate` (worst case = input upper bound + maxTokens), `:220-232` the ledger summary lines.
- `include/midigenesis/ai/provider.h:157-181` `StructuredResponse`, `:152` `ProviderFailure.retryAfterMs`.
- `src/qt/claude.cpp:300-392` `send`: headers map `res.headers` (lower-cased names, `src/qt/llm.cpp:418`), the
  `header()` lambda at :376, error path :377-381, success path :383-391, stream path :354-368.
- `src/qt/llm.cpp:466-490` compatible error parsing with `retry-after`.
- `src/qt/provider_factory.cpp:278-290`: entry points without an explicit budget get `maxRateLimitRetries = 0`
  already, and so do `src/qt/studioprefs.cpp:134` and `src/gui/ai_connection.cpp:294`. So the product already never
  resends a 429; FR-005 makes that hold for any caller that turns header pacing on.
- `tests/unit/test_budget.cpp:19` `FakeClock`, `:86` `paceDelaysThenRefuses` (pattern for the new test).
- `tests/core/CMakeLists.txt:1093-1099` (Qt-free budget checks registered under mg_core_tests).
**Testing**: a new Qt-free check `tests/ai/budget/mg1369_header_pace_check.cpp` with a scripted inner provider that
returns chosen rate-limit readings and a fake clock; a parser case for both header families.
**Constraints**: no network, no spend; mg_core stays Qt-free; no metric rows.

## Constitution Check

- I (platforms): no platform code. PASS.
- Qt-free core: the parser and pacing are mg_core; only the two adapters (already Qt) call the parser. PASS.
- Offline default / consent / no silent switch: pacing only waits or refuses; it never sends, resends or switches
  keys. PASS.
- Replay: off by default; a stored limit set without the field reads as off (FR-006). PASS.
- No metric registry rows. PASS.

## Project Structure

```text
include/midigenesis/ai/rate_limit.h          new: RateLimitReading, parseRateLimitHeaders()
src/ai/provider/rate_limit.cpp               new (mg_core)
include/midigenesis/ai/provider.h            StructuredResponse.rateLimit (optional)
include/midigenesis/ai/budget.h              BudgetLimits.paceFromHeaders; AttemptRecord.paceSource
src/ai/keys/budget.cpp                       headerPace() before send; 429 not retried when on; summary line
src/qt/claude.cpp, src/qt/llm.cpp            fill response.rateLimit from res.headers (ok and error paths)
tests/ai/budget/mg1369_header_pace_check.cpp new
tests/privacy_provider_r7.cmake              registration
```

## Phases

- Phase 0: [research.md](research.md).
- Phase 1: [data-model.md](data-model.md), [contracts/header-pace.md](contracts/header-pace.md),
  [quickstart.md](quickstart.md).

## Complexity Tracking

None. About 2 hours. Build in the same group as MG-1363 (`sendOnce` and the attempt log are shared).
