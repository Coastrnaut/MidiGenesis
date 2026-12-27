# Implementation Plan: Cost limits count enough

**Branch**: `feat/mg-5240-limits-count-enough` | **Date**: 2026-12-27 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/5240-mg-5240-limits-count-enough/spec.md`

## Summary

Three small corrections, all in the direction "never lower". (1) The rule that the key limit and the cost record use for an ending without usage gets one more condition and is
used by the window limit and the verb limit too. (2) The compatible client calls a usage "given" only with real counts. (3) The tool loop keeps the output tokens of each answer it sends back with thinking, and the one estimate function counts them.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Apple Clang)

**Primary Dependencies**: mg_core without Qt for the rule, the limits, the estimate and the tool loop; Qt 6 Core for the compatible client

**Storage**: none changed

**Testing**: a new Qt-free check `core.mg5240_*`; new cases in `core.r6_multikey_*`, `core.api_verb_route`, `test_local_compatible` and `test_api_thinking_roundtrip`; one offscreen studio test `test_mg5240_failed_request_counts`

**Target Platform**: Windows x64; Linux and macOS as development platforms (no platform code)

**Project Type**: desktop application and command-line programs

**Performance Goals**: none; the thinking blocks are written to text once more for each estimate, as the tool calls are today

**Constraints**: offline; no new request, resend or switch; no new words; thinking stays private; estimates without thinking unchanged to the token

**Scale/Scope**: 6 source files, 1 header field, 2 new test files

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Result |
|---|---|
| I. Native toolchains | Pass: no platform code |
| II. Local-first, deterministic core | Pass: the rule and the estimate stay in mg_core without Qt |
| III. Modular engines, safe integrations | Pass: limits get stricter; nothing more is sent, repeated or switched |
| IV. Verified MIDI correctness | Pass: no musical data changes |
| V. Proportionate, honest verification | Pass: red tests first, one planted fault for each condition |
| VI. No unsupported claims | Pass: research.md says that the pages don't state the billing of failed normal requests |
| VII. Privacy | Pass: only a number is kept, in memory; no content of the thinking is read out |
| Studio 2.0 durable composition and human control | Pass: the person's limit holds; notes made so far are kept |

After design: unchanged, no violation.

## Design

| Place | Change |
|---|---|
| `src/ai/keys/key_ring.cpp`, `keyRingCostWithoutUsage` | a refusal is `Release` only with 400 to 499, neither 408 nor 499; the same for the spend refusal |
| `src/ai/keys/budget.cpp`, `BudgetedProvider::recordResult` | the 0 branch asks the shared rule instead of `httpStatus >= 400` |
| `src/ai/keys/budget.cpp`, `estimateInputTokensUpperBound` | adds the missing part of each returned answer (research.md R4) |
| `src/ai/api_verb_route.cpp`, `settleFor` | `RateLimited`, `SpendRefused` and `NotSent` only when the shared rule or `failedBeforeSending` says 0; otherwise `Uncertain`. The words for a spend refusal are chosen by the failure's kind |
| `include/midigenesis/ai/provider.h`, `ChatTurn` | `std::int64_t answerTokens = 0`, last field |
| `src/ai/provider/toolloop.cpp`, two places | sets it beside `contentBlocks` |
| `src/qt/llm.cpp`, usage of the compatible answer | strict counts (research.md R3) |
| `src/ai/provider/batch_send.cpp` | comment only: names the page |

Unchanged on purpose: `provider_budget.cpp`, `spend_record.cpp`, `claude.cpp`, `stream.cpp`, `provider_factory.cpp`.

## Order and overlap

1. The agent of feat/mg-4843-4802-gate10 changes `api_verb_route.cpp` (settling), `provider_budget.cpp` and `provider_factory.cpp` now. No code here before the lead says that branch is fixed; then it is merged first.
2. After the merge the four places of FR-001 are read again, because the settling code may have moved.
3. Tests first in a commit of their own (`ChatTurn::answerTokens` comes with them, unused, so that they build). Then the changes.

## Project Structure

### Documentation (this feature)

```text
specs/5240-mg-5240-limits-count-enough/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/cost-decision.md
└── checklists/requirements.md, cost.md
```

### Source Code (repository root)

```text
include/midigenesis/ai/provider.h
src/ai/keys/key_ring.cpp, budget.cpp
src/ai/api_verb_route.cpp
src/ai/provider/toolloop.cpp, batch_send.cpp
src/qt/llm.cpp
tests/core_standalone/cost_counts_enough_check.cpp        (new)
tests/gui/test_mg5240_failed_request_counts.cpp           (new)
tests/ai/multikey/multikey_check.cpp, tests/ai/budget/api_verb_route_check.cpp
tests/qt/test_local_compatible.cpp, test_api_thinking_roundtrip.cpp
```

**Structure Decision**: existing single project; no new library or module.

## Complexity Tracking

No violation to justify.
