# Implementation Plan: MG-225 Melodic expectation

**Branch**: `worktree-agent-ab447a3fe205dd9b9` (spec dir `225-mg-225-melodic-expectation`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add `mg::gen::expect` to `mg_core`: `expectancy(p2, p1, c)` with a documented breakdown, and one
step-wise generator (`generateLine`) that builds a seeded rhythm grid and chooses each pitch from
in-scale candidates under variant-specific hard rules and expectancy weights. Five variants are
catalog strategies. An independent reviewer agent reviews code and tests; its report is stored as
evidence.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX
**Primary Dependencies**: `mg_core` (theory, registry, private `strategy_support.h`)
**Storage**: catalog fixtures (append-only)
**Testing**: new QtTest `test_melodic_expectation`; catalog tests; `cli.catalog`
**Target Platform**: Windows 11 x64
**Project Type**: library + CLI + desktop
**Performance Goals**: O(slots x candidates); 8 bars well under 50 ms
**Constraints**: deterministic; typed failure `expect.infeasible` when a hard rule cannot be met (no silent relaxation); Qt-free
**Scale/Scope**: 1 score function, 5 strategies

## Constitution Check

| Principle | Gate | Status |
|---|---|---|
| II Deterministic core | seeded stream only | PASS |
| V Test-first | red build before header | PASS (planned) |
| VI Honest claims | no claim of perceptual validity; review labelled as agent review | PASS |
| VII Provenance | concepts (Narmour, Meyer, Huron, Schellenberg) cited; original weights | PASS |

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/generators/melodic_expectation.h
src/generators/melodic_expectation.cpp
src/generators/catalog.cpp                 # append expect::registerMelodicExpectationStrategies(r)
tests/unit/test_melodic_expectation.cpp
tests/CMakeLists.txt                       # cli.catalog 145 -> 150
docs/catalog/{fixtures.json,strategies.md}
.autonomy/evidence/MG-225/independent-review.md
```

## Complexity Tracking

No violations.
