# Implementation Plan: Every lead engine follows the chords

**Branch**: `platform/macos-arm64` (macOS music lane) | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

`isLeadEngine(info)` and `runFollowingChords(registry, id, input, seedStream)` in `src/generators/melody.cpp`, declared
in `include/midigenesis/generators/math.h` beside `withChordSnap`. The mode sets `chord_snap` = 1 when declared, runs
through `GeneratorRegistry::run` (same validation and substream), then applies `snapStrongBeatsToChordTones`. No engine
or registration changes, so defaults and fingerprints are unchanged. One core test over the whole built-in registry,
written and compiled, not run.

## Technical Context

**Language/Version**: C++20 | **Dependencies**: `mg_core` | **Testing**: `lead_chord_follow_check` (CTest
`backlog.cap_0180.ac05_every_lead_engine_follows_chords`, `tests/generators/CMakeLists.txt`), timeout 600 s (runs every
lead engine twice); written and compiled, not run

## Constitution Check

| Principle | Status |
|---|---|
| I. Native toolchains | Pass |
| II. Deterministic core | Pass |
| III. Modular engines | Pass: one mode over the registry, no per-engine edits |
| IV. MIDI correctness | Pass: pitches change only on strong beats, inside the register |
| V. Test-first | Deviation by owner direction (written, not run) |
| VI. Honest claims | Pass: the plain mode's chord-ignoring count is reported, not hidden |
| VII. Provenance | Pass |

## Project Structure

```text
include/midigenesis/generators/math.h          isLeadEngine, runFollowingChords
src/generators/melody.cpp                      implementation beside withChordSnap
tests/core_standalone/lead_chord_follow_check.cpp
tests/generators/CMakeLists.txt
```

## Requests and decisions

- Lead/owner decision: chord following as the default for lead engines (changes catalogue fingerprints and fixtures).
- MGL/CLI/MCP: a user-facing switch for the mode. Lead: audit rows.
