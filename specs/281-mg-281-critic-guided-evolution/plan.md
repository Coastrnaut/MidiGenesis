# Implementation Plan: MG-281 Critic-guided evolution

**Branch**: `worktree-agent-a1d3e992cc6fb61ad` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add `include/midigenesis/evolution/critic_guided.h` and Qt-free `src/evolution/critic_guided.cpp`:
a versioned critique schema (`midigenesis.critique` v1) with strict JSON parsing and a published JSON schema for
provider structured output; `critiqueToOperators` mapping findings to MG-277 mutation targets and operator lists
(with typed rejections); `offlineCritique` deriving findings from MG-272 metric localization; a shared proposal
loop used by both `critiqueGuidedSearch` (severity-weighted localized draws) and `randomMutationSearch`
(uniform whole-catalog, automatic whole-piece target); and `runCriticAblation` running both arms over seeds with
equal proposal budgets, with a separate real-provider section. Deterministic per seed; locks preserved by
`applyMutation` and audited.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX

**Primary Dependencies**: mg_core: MG-277 `applyMutation`, `mutationCatalog`, `resolveMutationRegion`; MG-272 `localizeMetric`; metric registry; core Json, RandomStream, Result, validate

**Storage**: none (reports are returned as JSON values)

**Testing**: QtTest `test_critic_guided`: schema parsing (valid, every invalid kind), conversion oracle (regions, families, rejection reasons), offline critic determinism and region correctness, equal budgets, determinism, lock preservation, guided > random on a fixture whose fitness depends only on the criticised bars (8 seeds), provider separation (offline/mock/model), typed errors and cancellation

**Target Platform**: Windows x64 native

**Project Type**: core library

**Performance Goals**: an 8-seed x 2-arm x 80-proposal ablation on an 8-bar fixture runs in a few seconds in Debug

**Constraints**: <= 64 findings, text <= 500 chars, budget 1..100 000, 1..64 seeds; no network, no Qt, no clock in results

**Scale/Scope**: 1 header, 1 source, 1 test, docs section, research note

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Offline deterministic core | Pass: no provider call; critique supplied as data |
| III Modular engines | Pass: evolution-only; orchestration and AI layers untouched |
| IV Locks | Pass: moves only through MG-277; locked-track findings rejected; lock audit in tests |
| V Test-first | Pass: red log `.autonomy/evidence/MG-281/red-phase-build.log` |
| VI Honest quality | Pass: fitness labelled as metric/critic score, not musical quality; real provider results "not run" |
| VII Provenance | Pass: register S049, S050, S063 cited for evolutionary music and evaluation caution; mocks labelled |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/evolution/critic_guided.h
src/evolution/critic_guided.cpp
tests/unit/test_critic_guided.cpp
docs/evolution/mutation-catalog.md                # + critic-guided evolution section
docs/research/round2-musical-intelligence.md      # + MG-281 note
```

## Complexity Tracking

None.
