# Implementation Plan: MG-266 Form and recurrence metrics

**Branch**: `worktree-agent-a44911bbfdb06deb1` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add the `form` family (6 descriptors) in Qt-free `src/analysis/metric_form.cpp`, appended after `texture`.
Bar material = set of (sixteenth slot, pitch above the bar's lowest onset pitch) of pitched onsets; the
bar-by-bar Jaccard matrix over at most the first 256 bars (65,536 comparisons) feeds mean self-similarity,
repeated block coverage (diagonal runs of identical bars), bar recurrence (>= 0.75), form section contrast
(consecutive sections) and checkerboard boundary novelty (2 bars per side, at declared section starts).
Phrase-length entropy uses the baseline melody line (`melodyLineOf`) split at rests of one beat or more.
Public API: `formSelfSimilarityMatrix(c)`, `formNoveltyCurve(c)`, `phraseLengths(c)`,
`computeFormDescriptors(c)`. No change to frozen baseline code.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Python 3 stdlib oracle

**Primary Dependencies**: mg_core (TimeMap, `detail::melodyLineOf`, `detail::isPitched`), registry helpers

**Storage**: none

**Testing**: QtTest `test_metric_form`; `oracle.metric_families`; `core.metric_baseline`; `benchmark.round1_baseline`

**Target Platform**: Windows x64 native

**Project Type**: core library

**Performance Goals**: O(N log N + min(B, 256)^2 x bar-material size); 2,000-bar input < 1 s Debug

**Constraints**: baseline byte-identical; deterministic; no Qt; no copied code (FMP notebooks CC BY-NC-SA: concepts only)

**Scale/Scope**: 6 metrics; registry 86 -> 92

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Offline deterministic core | Pass: pure function, Qt-free, core-only preset |
| III Modular engines | Pass: new family behind registry hooks |
| IV MIDI correctness | Not affected |
| V Test-first | Pass: red build to `.autonomy/evidence/MG-266/red-phase-build.log`; oracle extension |
| VI Honest quality | Pass: descriptors; no "more repetition is better"; cap disclosed |
| VII Provenance | Pass: Foote 2000 (S028) checkerboard novelty, Muller FMP (S029) SSM/recurrence concepts, Caplin (S017) phrase/form vocabulary, Harte (S013) not used |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/analysis/metric_registry.h  # + form API
src/analysis/metric_form.cpp                    # new
src/analysis/metric_families.h                  # + formSpecs, computeFormMetrics
src/analysis/metric_registry.cpp                # append family
tests/unit/test_metric_form.cpp                 # new: AABA, transposed AABA, shuffled, phrases, cap, unknowns
tests/oracles/metric_family_oracle.py           # + form section
docs/metrics/*                                  # regenerated + round2-families.md form section
```

Migration: append-only; `metric_tool dump` already carries notes, roles, meters, ppq and sections (start_bar, bars).

## Complexity Tracking

Quadratic SSM accepted with a hard 256-bar cap (documented; explanation states when the cap applies).
