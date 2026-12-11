# Implementation Plan: Plan stage output limit, bounded continuation and single stop code

**Branch**: `specs/r8-next2` (spec folder `specs/1128-mg-1128-plan-output-limit-continuation`) | **Date**: 2026-12-11 |
**Spec**: [spec.md](spec.md)

## Summary

Give the MG-593/625 planner (src/orchestration/llm_song_plan.cpp) a continuation step: when a model reply stops at
max_tokens with text, record and hand back exactly one continuation request (the cut-off reply as the assistant turn
plus a fixed "continue" user turn), carrying the plan limit. Join the texts and run the normal plan check. Map every
plan stop to one code (`provider.max_tokens` also for the empty-text case that `normalizeResponse` now turns into
`response.truncated`). In the runner (tests/tools/real_validation.cpp, `aisong`), keep `--plan-max-tokens` apart from
`--max-tokens` everywhere (dry run, reservation, request), reserve the continuation's worst case before its send,
refuse on shortfall with `budget.tokens`, never resend an uncertain continuation, and add the observability fields
to result.json with `"schema": "mg.real.aisong/1"`.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang dev platforms)

**Primary Dependencies**: mg_core orchestration planner (Qt-free), ai provider types (StopReason, normalizeResponse),
the runner's WireState/reservation and ReplayProvider checkpoint

**Storage**: song workspace records (plan requests recorded before send, as today); result.json in the run folder

**Testing**: tests/core_standalone/llm_song_plan_check.cpp (planner A1-A3 parts, scripted replies);
tests/qt/test_real_validation_* mock-only runner test (A1 dry run, A3 reserve and resume, A4 result.json);
L1-L2 live only under an owner-approved cap

**Target Platform**: Windows x64 of record; Linux and macOS dev builds

**Project Type**: desktop app library + test tool

**Performance Goals**: none beyond one extra request in the cut-off case

**Constraints**: mg_core stays Qt-free; no new network use; no automatic resend of uncertain requests; no silent
provider switch; start after the experiments, never on the frozen build or bin-root

**Scale/Scope**: about 150-250 changed lines plus tests; observability may split off at implement (spec Assumptions)

## Constitution Check

| Principle | Result |
|---|---|
| Qt-free core: planner change in mg_core with no Qt | pass |
| Offline default and consent: no new destinations; continuation uses the same consented provider and budget | pass |
| No automatic resend of uncertain requests (Round 3 rules) | pass (FR-005) |
| Save before send; reserve budget durably | pass (FR-004) |
| Mocks never count as real models | pass (mock flag in record) |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/orchestration/llm_song_plan.h   kMaxLlmPlanContinuationTurns = 1; provenance continuation count
src/orchestration/llm_song_plan.cpp                  continuation step, single stop code, join + check
tests/core_standalone/llm_song_plan_check.cpp        planner cases A1-A3 (scripted)
tests/tools/real_validation.cpp                      aisong: plan limit separation, reservation, result.json fields
tests/qt/test_real_validation_*.cpp                  mock runner cases A1, A3 (resume), A4
```

**Structure Decision**: the continuation lives in the planner so the studio and the runner share it; the runner only
prices, reserves, records and reports.

## Complexity Tracking

None.
