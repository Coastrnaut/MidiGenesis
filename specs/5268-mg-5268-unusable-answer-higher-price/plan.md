# Implementation Plan: An answer that can't be used counts at the higher price of two models

**Branch**: `feat/mg-5239-paid-client` | **Date**: 2026-12-28 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/5268-mg-5268-unusable-answer-higher-price/spec.md`

## Summary

One new shared function works out the worst case of an answer without a full usage at the prices of both models and gives the higher one, with the model that it belongs to. The four limits ask it instead of asking only at the price of the model asked for. In the session it replaces the guard that MG-5239 put there.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Apple Clang)

**Primary Dependencies**: none new; mg_core and mg_ai without Qt

**Storage**: formats unchanged. The song project's record gets a higher use for such an attempt, as after MG-5240

**Testing**: new cases in `tests/core_standalone/cost_counts_enough_check.cpp`, in a part of its own (`other_model`, test `core.mg5268_other_model`)

**Target Platform**: Windows x64; Linux and macOS as development platforms

**Project Type**: desktop application and command-line programs

**Performance Goals**: at most two more small sums for each answer without a full usage

**Constraints**: offline; no request, resend or stop is added; no text for a question or a consent changes; no limit counts less than today

**Scale/Scope**: 1 header, 4 source files, 1 test file

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Result |
|---|---|
| I. Native toolchains | Pass: no platform code |
| II. Local-first, deterministic core | Pass: a pure function of prices and counts |
| III. Modular engines, safe integrations | Pass: limits count more, never less; no new way to send |
| IV. Verified MIDI correctness | Pass: no musical data |
| V. Proportionate, honest verification | Pass: tests first with a red run; planted faults only after the owner's yes |
| VI. No unsupported claims | Pass: an unknown cost is called unknown |
| VII. Privacy | Pass: the reason names a model, as after MG-4969; nothing else is stored |
| Studio 2.0 durable composition and human control | Pass: nothing changes for the person's decisions |

After design: unchanged, no violation.

## Design

| Place | Change |
|---|---|
| `include/midigenesis/ai/budget.h`, `src/ai/keys/budget.cpp` | new `worstCaseOfAnswer(held, counts, prices, asked, served)`, contract in [contracts/worst-case.md](contracts/worst-case.md); the small helper "the held tokens at the prices of model X" is shared with `bookAnswer`, whose results don't change |
| `src/ai/keys/budget.cpp`, `BudgetedProvider::recordResult` | the session: amount, model and reason from the shared function; the model also decides the price list of the request's own cost record. MG-5239's guard goes away |
| `src/workspace/provider_budget.cpp`, `PersistentBudgetProvider::forward` | the song project: a higher amount is written as the attempt's use when tokens or cost are above what was held |
| `src/ai/api_verb_route.cpp`, `ApiVerbRoute::send` | the single AI action: the amount is booked when it is above the reservation |
| `src/ai/provider/batch_send.cpp`, `BatchSender::book` | the batch: held tokens and cost come from the batch's record; amount and reason from the shared function |

## Project Structure

```text
specs/5268-mg-5268-unusable-answer-higher-price/
  spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
  contracts/worst-case.md
  checklists/requirements.md, money.md
```

## Complexity Tracking

No violation to explain.
