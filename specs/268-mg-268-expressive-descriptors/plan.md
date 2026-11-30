# Implementation Plan: MG-268 Expressive descriptors

**Branch**: `worktree-agent-a44911bbfdb06deb1` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add the `expressive` family (6 descriptors) in Qt-free `src/analysis/metric_expressive.cpp`, appended after
`development`. Melody-line Pearson(pitch, velocity); per-bar mean velocity range of pitched notes; capped
gate ratio per pitched track; tick-weighted relative tempo deviation from the tempo map; phrase-final
duration ratio on MG-266 melody phrases (shared helper `detail::melodyPhrases`, extracted from
`phraseLengths` without behaviour change); eta-squared of velocity by MG-263 grid position. A single
constant-velocity rule makes the three velocity-based descriptors unknown ("no dynamics recorded").
Public API: `computeExpressiveDescriptors(c)`.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Python 3 stdlib oracle

**Primary Dependencies**: mg_core (TimeMap tempos/BPM, `detail::melodyLineOf`, MG-263 `makeSixteenthGrid`, MG-266 phrase rule)

**Storage**: none

**Testing**: QtTest `test_metric_expressive`; `oracle.metric_families`; `core.metric_baseline`; `benchmark.round1_baseline`; `test_metric_form` (phrase helper regression)

**Target Platform**: Windows x64 native

**Project Type**: core library

**Performance Goals**: O(N log N); reference song well under 1 s Debug

**Constraints**: baseline byte-identical; deterministic; no Qt; no copied code

**Scale/Scope**: 6 metrics; registry 97 -> 103 (>= 100 target)

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Offline deterministic core | Pass |
| III Modular engines | Pass: new family; phrase helper shared via the internal families header |
| IV MIDI correctness | Not affected (velocity, tempo map read only) |
| V Test-first | Pass: red build to `.autonomy/evidence/MG-268/red-phase-build.log`; oracle extension |
| VI Honest quality | Pass: descriptors only; velocity is not loudness; constant velocity is reported as missing, not as 0 |
| VII Provenance | Pass: Friberg et al. 2006 (S026, KTH phrasing/articulation/final-lengthening rules) and Todd 1992 (S027, phrase-arch dynamics) as concepts only, no Director Musices code |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/analysis/metric_registry.h  # + computeExpressiveDescriptors
src/analysis/metric_expressive.cpp              # new
src/analysis/metric_form.cpp                    # extract detail::melodyPhrases (phraseLengths unchanged)
src/analysis/metric_families.h                  # + expressiveSpecs, computeExpressiveMetrics, melodyPhrases
src/analysis/metric_registry.cpp                # append family
tests/unit/test_metric_expressive.cpp           # new
tests/oracles/metric_family_oracle.py           # + expressive section
docs/metrics/*                                  # regenerated + round2-families.md section
```

Migration: append-only; dump already carries velocities, tempos, meters and ppq.

## Complexity Tracking

None.
