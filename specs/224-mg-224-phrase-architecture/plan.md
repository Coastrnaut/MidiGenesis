# Implementation Plan: MG-224 Phrase architecture

**Branch**: `worktree-agent-ab447a3fe205dd9b9` (spec dir `224-mg-224-phrase-architecture`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add `mg::gen::phrase` to `mg_core`: `makePlan(Structure, unitBars)` returns a typed plan (units with
formal functions, phrases, cadences, elision flags); `realize(plan, input, rng)` writes a melody
that honours material relations and melodic cadences, reusing MG-223 `fragment` for continuations.
Eight catalog strategies tile plans over the requested bars.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX
**Primary Dependencies**: `mg_core` (theory, registry, MG-223 motif transforms)
**Storage**: catalog fixtures (append-only regeneration)
**Testing**: new QtTest `test_phrase_architecture`; catalog tests; `cli.catalog`
**Target Platform**: Windows 11 x64
**Project Type**: library + CLI + desktop
**Performance Goals**: realisation linear in notes; 16-bar plan well under 50 ms
**Constraints**: deterministic; Qt-free core; typed errors
**Scale/Scope**: 8 structures, 8 strategies

## Constitution Check

| Principle | Gate | Status |
|---|---|---|
| II Deterministic core | seeded stream only, no Qt | PASS |
| IV Fail closed | missing tonic/dominant in register -> `phrase.infeasible` | PASS |
| V Test-first | `test_phrase_architecture` red before header exists | PASS (planned) |
| VI Honest claims | melodic cadences only; harmony metadata not claimed as generated | PASS |
| VII Provenance | Caplin, Schoenberg, Rothstein concepts | PASS |

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/generators/phrase_architecture.h
src/generators/phrase_architecture.cpp
src/generators/catalog.cpp              # append phrase::registerPhraseArchitectureStrategies(r)
tests/unit/test_phrase_architecture.cpp
tests/CMakeLists.txt                    # cli.catalog 137 -> 145
docs/catalog/{fixtures.json,strategies.md}
```

## Complexity Tracking

No violations.
