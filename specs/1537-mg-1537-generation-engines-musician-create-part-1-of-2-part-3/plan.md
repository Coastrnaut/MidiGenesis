# Implementation Plan: Melody generation keeps fixed anchor notes

**Branch**: `platform/macos-arm64` (macOS music lane) | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

`search::anchoredMelody(in, anchors, maxLeap, rng)` in `src/generators/melody_search.cpp` (declared with
`MelodyAnchor` in `include/midigenesis/generators/melody_search.h`) builds the MG-222 beat-grid problem, cuts each grid
cell around the anchors, adds one single-pitch cell per anchor and solves it with `solveMinCost` (seeded noise 0.5).
Range and leap hold by construction: candidates are register pitches and `transitionOk` enforces the leap. One retry
lifts the strong-beat chord-tone rule; else `melody.anchor_infeasible`. One core test, written and compiled, not run.

## Technical Context

**Language/Version**: C++20 | **Dependencies**: `mg_core` | **Testing**: `melody_anchor_check` (CTest
`backlog.cap_0180.ac03_melody_keeps_anchor_notes`, `tests/generators/CMakeLists.txt`); written and compiled, not run

**Constraints**: deterministic; the search_* strategies and their fixtures unchanged (new function only)

## Constitution Check

| Principle | Status |
|---|---|
| I. Native toolchains | Pass |
| II. Deterministic core | Pass |
| III. Modular engines | Pass: a new entry point on the existing solver |
| IV. MIDI correctness | Pass: positive durations, no overlaps |
| V. Test-first | Deviation by owner direction (written, not run) |
| VI. Honest claims | Pass |
| VII. Provenance | Pass: textbook CSP/DP (MG-222 provenance) |

## Project Structure

```text
include/midigenesis/generators/melody_search.h     MelodyAnchor, anchoredMelody
src/generators/melody_search.cpp                   implementation
tests/core_standalone/melody_anchor_check.cpp       core test
tests/generators/CMakeLists.txt                    registration
```

## Requests to other lanes

- MGL/CLI/MCP: an anchor input for melody generation (e.g. fixed notes in an MGL melody line) calling `anchoredMelody`.
- Lead: audit rows.
