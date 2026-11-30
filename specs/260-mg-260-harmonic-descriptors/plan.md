# Implementation Plan: MG-260 Harmonic descriptors

**Branch**: `worktree-agent-a294d65e9bdf6786d` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add the `harmony.ext` family (6 metrics) in Qt-free `src/analysis/metric_harmonic.cpp`, appended after
the interval family. New public API: `HarmonicSettings { std::vector<int> tensions; }`,
`harmonicSettingsFrom(c)` (metadata `analysis.tensions`, e.g. "2,9"), and
`computeHarmonicDescriptors(c, settings)`; `computeExtendedMetrics` uses the metadata settings.
Progression descriptors operate on merged chords (equal root and pitch-class set). Tests:
synthetic harmony comparisons with hand arithmetic and intentional-tension cases in
`tests/unit/test_metric_harmonic.cpp`; the oracle gains a harmony section.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Python stdlib oracle

**Primary Dependencies**: mg_core (theory::pc, chord map)

**Storage**: none

**Testing**: QtTest `test_metric_harmonic`; `oracle.metric_families`; `core.metric_baseline`

**Target Platform**: Windows x64 native

**Project Type**: core library

**Performance Goals**: chord-tone duration is O(notes x chords); reference song (about 7000 notes x 160 chords) < 1 s Debug

**Constraints**: baseline unchanged and independent of settings; deterministic; no Qt

**Scale/Scope**: 6 metrics; registry 51 -> 57

## Constitution Check

| Principle | Status |
|---|---|
| I, II, III | Pass |
| V | Pass: red phase recorded; oracle |
| VI | Pass: dissonance may be intentional (declared tensions); conformance kinds labelled; no taste claim |
| VII | Pass: textbook cadence categories (authentic/plagal/half/deceptive) independently coded |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/analysis/metric_registry.h  # + HarmonicSettings, harmonicSettingsFrom, computeHarmonicDescriptors
src/analysis/metric_harmonic.cpp                # specs + computation
src/analysis/metric_families.h                  # + harmonicSpecs, computeHarmonicMetrics
src/analysis/metric_registry.cpp                # append family; extended metrics use metadata settings
tests/unit/test_metric_harmonic.cpp
tests/oracles/metric_family_oracle.py           # + harmonic section
docs/metrics/*                                  # regenerated + round2-families.md harmony section
```

## Complexity Tracking

None.
