# Implementation Plan: Expression strategies shape the notes of an existing part

**Branch**: `platform/macos-arm64` (macOS music lane) | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

`ex::shapeExpression(id, notes, in, rng)` in `src/generators/textures/expression_generation.cpp` (declared in
`include/midigenesis/generators/expression_generation.h`) applies the six MG-248 rules to given notes, keeping order,
count and pitches. It reuses the rule maps (`ritardandoMap`, `rubatoMap`, `metricWeight`) and draws from the stream in
the same pattern as the generating strategies, but it is a separate path: `expressionStrategy` and the registered
strategies are not touched, so their output is byte-identical. One core test, written and compiled, not run.

## Technical Context

**Language/Version**: C++20 | **Dependencies**: `mg_core` only | **Storage**: N/A

**Testing**: `expression_shaping_check` (CTest `backlog.cap_0180.ac02_expression_shapes_existing_notes`, registered in
`tests/generators/CMakeLists.txt`); written and compiled, not run

**Constraints**: deterministic; MG-248 outputs unchanged; positive durations; no pitch writes

## Constitution Check

| Principle | Status |
|---|---|
| I. Native toolchains | Pass |
| II. Deterministic core | Pass: seeded stream only |
| III. Modular engines | Pass: a second entry point beside the strategies |
| IV. MIDI correctness | Pass: positive durations, notes kept inside the bars |
| V. Test-first | Deviation by owner direction (written, not run) |
| VI. Honest claims | Pass: tempo map, pedal and controllers are stated as not produced |
| VII. Provenance | Pass |

## Project Structure

```text
include/midigenesis/generators/expression_generation.h      shapeExpression declaration
src/generators/textures/expression_generation.cpp           shaping rules
tests/core_standalone/expression_shaping_check.cpp           core test
tests/generators/CMakeLists.txt                             registration
```

**Structure Decision**: beside the strategies whose rules it applies; a separate function so the strategies cannot drift.

## Requests to other lanes

- CLI/MCP: a command or tool that shapes a track with an ex_* strategy (calls `ex::shapeExpression`).
- Follow-up (new feature): tempo-map, sustain-pedal and controller shaping, which no ex_* strategy produces today.
- Lead: audit rows for the new test.
