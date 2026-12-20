# Implementation Plan: MGL decompile keeps unequal chord splits in a bar

**Branch**: `feat/g011-mgl` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

## Summary

In the decompiler's per-bar harmony step, a bar whose chord pieces cover it without gaps but unequally is written as N
equal parts (N = bar length / gcd of the piece boundaries, N <= 16, whole ticks), each piece's symbol repeated over its
parts. The round-trip projection merges adjacent same-chord pieces within a bar, so `C C C G` equals C (3 beats) + G
(1 beat).

## Technical Context

**Language/Version**: C++20, CMake presets
**Primary Dependencies**: mg_core (src/mgl/decompiler.cpp); Qt-free
**Testing**: new Qt-free core check `mgl.decompile_two_chords` (tests/core_standalone/mgl_decompile_two_chords_check.cpp,
registered in tests/mgl/CMakeLists.txt): planted 4/4 song with C 3 beats + G 1 beat, a 3/4 bar 2+1, an equal split, a
gap bar; existing `mgl.r6_decompile_overlap_lossless`, `mgl.decompile.plan_level_roundtrip`, `cli.mgl_decompile_*`
and (Qt builds) `mgl.decompile` must pass
**Target Platform**: Windows x64 of record; Linux, macOS development
**Project Type**: library + CLI
**Constraints**: equal-split bars byte-identical; round trips exact by the projection
**Scale/Scope**: one function region of decompiler.cpp, the projection's chord list, one test, versioning.md

## Constitution Check

- I C++/CMake: PASS. II Qt-free deterministic core: PASS. III no engine change: PASS. IV MIDI correctness: notes kept
  exactly by PATCH; chord facts per tick equal: PASS. V own and touched tests: PASS. VI no quality claim: PASS.
  VII no new data: PASS.

## Project Structure

```text
src/mgl/decompiler.cpp                                  bar split: equal parts on the gcd grid; projection merge
tests/core_standalone/mgl_decompile_two_chords_check.cpp (new)
tests/mgl/CMakeLists.txt                                (register mgl.decompile_two_chords)
docs/mgl/grammar/versioning.md                          (recorded behaviour change row)
```

## Design

1. For each bar: sort pieces; require contiguous cover from bar start to bar end (else refuse as today). If all
   pieces are equal length, unchanged path. Else g = gcd of every boundary offset (piece starts and the bar length);
   N = barLen / g; if N > 16 refuse; for each piece push its symbol (end - start) / g times.
2. Projection: after cutting chords per bar, merge consecutive entries with the same start-adjacent tick, same bar,
   symbol, root, pitch classes and bass.

## Complexity Tracking

None.
