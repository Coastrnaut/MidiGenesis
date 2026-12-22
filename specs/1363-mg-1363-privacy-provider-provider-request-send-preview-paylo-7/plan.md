# Implementation Plan: Verified stop at the tool-turn ceiling and a retained 429 (MG-1363)

**Branch**: `feat/spec-ahead-7` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Two Qt-free additions in mg_core, behind options that are off by default:

1. A ceiling verdict (`include/midigenesis/ai/ceiling_verdict.h`, `src/ai/provider/ceiling_verdict.cpp`, picked up by the
   `src/CMakeLists.txt` glob) that compares `ToolLoopResult` (providerCalls, limitReached, finalTurn, stoppedByTool;
   `include/midigenesis/ai/toolloop.h:105-130`), the options that were set (`maxIterations`, `finalTurnWithoutTools`),
   an independent transport count and the reserved requests of the role's MG-678 precheck (`PlanPrecheck`,
   `include/midigenesis/ai/budget.h:215-235`).
2. An arm wait after a 429 in `BudgetedProvider::send` (`src/ai/keys/budget.cpp:520-560`): a new `RetryPolicy` field
   `holdNextAfterRateLimit` (default false, `include/midigenesis/ai/resilience.h:19-28`). When set and `decideRetry`
   does not retry a RateLimited failure, the provider records the failure's `retryAfterMs` on the attempt as
   `AttemptRecord::armWaitMs` (new, default -1, `budget.h:139-154`) and holds its next send until `clock_.nowMs()`
   reaches the 429 time plus that wait (inside `pace`, `budget.cpp:461-474`, which already sleeps on `BudgetClock`).
   The summary text (`budget.cpp:225-230`) adds ` arm_wait=<ms>` only when the field is >= 0, so old output is
   byte-identical.

Key rollover is untouched: `classOf(RateLimited)` is `RefusedByProvider` (`src/ai/keys/key_ring.cpp:479`) and
`decideRollover` (`key_ring.cpp:434`) takes no rate-limit trigger; the test asserts this holds.

## Technical Context

**Language/Version**: C++20 (MSVC, Clang, GCC). **Primary Dependencies**: mg_core only. **Storage**: none (in-memory
ledger; no stored format changes). **Testing**: CTest, `mg_core_tests` program `final_turn_check` (extend,
`tests/core_standalone/final_turn_check.cpp`, registered `tests/core/CMakeLists.txt:2231-2235`) and
`budget_limits_check` (`tests/core_standalone/budget_limits_check.cpp`, `tests/orchestration/CMakeLists.txt:138-142`).
**Target Platform**: Windows x64 (record), Linux, macOS. **Project Type**: library. **Performance Goals**: n/a.
**Constraints**: no provider calls; scripted providers and a fake `BudgetClock` only. **Scale/Scope**: ~2.5 h.

## Constitution Check

- Qt-free core: new code in src/ai, mg_core only. PASS.
- Offline default, no silent resend or switch: the hold only delays; it never resends. No key switch on 429. PASS.
- Stored data replays unchanged: no stored field added; text output unchanged when the field is unset. PASS.
- Mocks never count as real models: tests use scripted providers. PASS.
- No metric registry rows. PASS.

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/ai/ceiling_verdict.h     (new)
src/ai/provider/ceiling_verdict.cpp          (new)
include/midigenesis/ai/resilience.h          (RetryPolicy::holdNextAfterRateLimit)
include/midigenesis/ai/budget.h              (AttemptRecord::armWaitMs, holdUntilMs_)
src/ai/keys/budget.cpp                       (record + hold)
tests/core_standalone/final_turn_check.cpp   (ceiling cases + planted hidden retry)
tests/core_standalone/budget_limits_check.cpp (429 arm-wait case + planted replay)
tests/core/CMakeLists.txt, tests/orchestration/CMakeLists.txt (two add_test lines)
```

## Complexity Tracking

None.
