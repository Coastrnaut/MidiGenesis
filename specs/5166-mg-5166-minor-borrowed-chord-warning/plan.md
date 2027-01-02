# Implementation Plan: Warning for bIII, bVI and bVII in minor keys

**Branch**: `feat/small-s1-music-language` | **Date**: 2027-01-01 | **Spec**: [spec.md](spec.md)

## Summary

One function in the theory part finds a flat on a degree that is already lowered and words it; the plan check and the two fit commands use it.

## Technical Context

**Language**: C++20, Qt-free core | **Storage**: none | **Testing**: CTest, in the gate | **Constraints**: no chord changes; grammar and language version untouched

## Constitution Check

Core without Qt and network; no chord changes, so no version is needed: passes. No risk area (decision 494).

## Files

```text
include/midigenesis/theory/theory.h, src/theory/harmony.cpp   loweredTwice(numeral, key)
src/mgl/harmony.cpp                                           checkHarmony: mgl.harm.flat_on_lowered
src/mgl/diagnostic_registry.cpp                               its row
src/cli/main.cpp                                              note for --chords
tests/core_standalone/mg5166_lowered_numeral_check.cpp, tests/mgl/CMakeLists.txt, tests/cli/preview_fit.cmake
docs/mgl/grammar.md                                           one sentence, twice
```

## Design

The rule: accidental -1, no `/target`, and the scale's degree is lower than major's. The plain numeral is the same text without `b`; both
chords come from `romanToChord`, so the words can't differ from the sound. The warning stands at the chord's path, once for each written place.
The generated lists (`resources/mgl/diagnostics.json`, the quality page) follow at the end of the group. No data model, no contract.
