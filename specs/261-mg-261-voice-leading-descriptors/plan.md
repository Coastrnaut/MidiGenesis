# Implementation Plan: MG-261 Voice-leading descriptors

**Branch**: `worktree-agent-a698a932ba2dd3cbd` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add the `voice` family (6 descriptors) in Qt-free `src/analysis/metric_voice.cpp`, appended after the
`harmony.ext` family. Shared sonority stream: sorted distinct pitches sounding at each distinct pitched
onset over all non-drum tracks. Public additions: `voiceLeadingAssignmentCost(a, b)` (minimal circular
pitch-class assignment; bitmask dynamic programme in C++, brute-force permutation search in the tests and
the Python oracle) and a style-target table in new `src/analysis/metric_style.cpp`
(`styleTargets()`, `findStyleTarget()`, `interpretMetric()`, `styleFrom()`), which MG-264 extends with
groove genres. The 39-metric baseline, `metricCatalog()` and the composite are untouched.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Python 3 stdlib oracle

**Primary Dependencies**: mg_core (theory::pc, chord map, Composition)

**Storage**: none

**Testing**: QtTest `test_metric_voice`; `oracle.metric_families`; `core.metric_baseline`; `benchmark.round1_baseline`

**Target Platform**: Windows x64 native

**Project Type**: core library

**Performance Goals**: sonority sweep O(notes x active notes); assignment DP O(2^12 x 12 x 12) worst case per transition, typical sets of 3-5 pitch classes; reference song < 1 s Debug

**Constraints**: baseline values byte-identical; deterministic; no Qt in mg_core; no copied code (GPL tools such as music21-derived or jSymbolic code are not used)

**Scale/Scope**: 6 metrics; registry 57 -> 63; style table with 3 styles

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass: MSVC/CMake presets only |
| II Offline deterministic core | Pass: pure functions of the composition |
| III Modular | Pass: new family file, registry append only |
| IV MIDI correctness | Not affected |
| V Test-first | Pass: failing build recorded to `.autonomy/evidence/MG-261/red-phase-build.log`; brute-force oracle |
| VI Honest quality | Pass: descriptors, never "better"; style targets advisory and uncalibrated; parallels/crossings may be intentional |
| VII Provenance | Pass: Tymoczko 2006 (S014) minimal voice leading and Huron 2001 (S002) part-writing principles cited; independent implementation |

Post-design re-check: pass.

## Project Structure

### Documentation (this feature)

```text
specs/261-mg-261-voice-leading-descriptors/
├── plan.md  research.md  data-model.md  quickstart.md
├── contracts/voice-metrics-api.md
├── checklists/requirements.md, metric-quality.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/analysis/metric_registry.h  # + voiceLeadingAssignmentCost, StyleTarget API
src/analysis/metric_voice.cpp                   # specs + computation (new)
src/analysis/metric_style.cpp                   # style-target table + interpretation (new)
src/analysis/metric_families.h                  # + voiceSpecs, computeVoiceMetrics
src/analysis/metric_registry.cpp                # append family to registry + extended metrics
tests/unit/test_metric_voice.cpp                # new QtTest suite
tests/oracles/metric_family_oracle.py           # + voice section (exhaustive assignment)
docs/metrics/*                                  # regenerated catalog/json + round2-families.md voice section
```

**Structure Decision**: follow the MG-258..260 family pattern exactly.

## Complexity Tracking

None.
