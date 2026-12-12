# Implementation Plan: Generator density changes note count in the set direction

**Branch**: `feat/mg-1246-1283-portability-export` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

## Summary

Add the opt-in parameter `density_level` (0..1, default -1 = off) to the six contour strategies. At 0 or above the phrase
generator uses a fractional grid of 1 + 3 x level notes per beat (Bresenham spread of floor/ceil steps per beat). With the
default, the code path is the existing one, so every pinned output is unchanged. A CLI test previews each strategy at
0.2/0.4/0.6/0.8 (seed 1, 8 bars) and asserts the 0.6 > 0.4 note count and monotone counts; an MGL case compiles
`contour_arch` at 0.4 and 0.6.

## Technical Context

**Language/Version**: C++20; CMake 3.25+
**Primary Dependencies**: mg_core (Qt-free)
**Testing**: new CTest `cli.density_level_direction` (CMake script over `midigenesis preview` and `mgl compile`);
existing `cli.r6_param_integrity`, chord-aware engine checks, catalog and golden tests unchanged
**Target Platform**: Windows x64 record; Linux/macOS CI
**Constraints**: default outputs byte-identical; discovery lab never samples opt-in parameters (MG-621)
**Scale/Scope**: catalog.cpp (6 strategies), generators.h PhraseSpec, melody.cpp generatePhrase

## Constitution Check

II deterministic (seeded, no new randomness consumed at default), IV MIDI correctness (grid ticks are integers from
beat ticks), V test-first (CLI test written first, fails before the change: unknown parameter), VI honest (level is
documented as average notes per beat, strict comparison pinned for seed 1). PASS.

## Project Structure

```text
include/midigenesis/generators/generators.h   # PhraseSpec: double densityLevel = 0
src/generators/melody.cpp                     # fractional grid when densityLevel > 0
src/generators/catalog.cpp                    # kDensityLevel ParamSpec (optIn) on the contour family
tests/cli/density_level.cmake                 # new test driver
tests/cli/CMakeLists.txt                      # registration
```

## Design

- Grid: n = 1 + 3L, k = floor(n), f = n - k. For beat j of the phrase: steps_j = k + (floor((j+1)f) > floor(jf) ? 1 : 0),
  capped at 4; step ticks = beatTicks / steps_j (integer division as today). Positions are listed in time order and the
  existing per-position logic (edges, rests, contour index, chord snap, lengthening) runs unchanged over them, with
  `x` = position index / (positions - 1).
- When L = 0 the existing loop runs as is (no new RNG draws, no new arithmetic).

## Complexity Tracking

None.
