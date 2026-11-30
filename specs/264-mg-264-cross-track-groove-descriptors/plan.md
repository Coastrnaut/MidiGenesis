# Implementation Plan: MG-264 Cross-track groove descriptors

**Branch**: `worktree-agent-a698a932ba2dd3cbd` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add the `groove` family (5 descriptors) in Qt-free `src/analysis/metric_groove.cpp`, appended after
`rhythm.ext`. Parts = tracks with notes. Alignment and timing use raw ticks with a thirty-second-note
tolerance (ppq / 8); coverage, collisions and accent agreement use the MG-263 sixteenth grid with declared
swing (shared helper exported from metric_rhythm.cpp through metric_families.h). Genre-conditioned targets
(`house`, `funk`, `rock`, `hiphop`) are appended to the style-target table in metric_style.cpp. Public API:
`computeGrooveDescriptors(c, RhythmSettings)`. `metric_tool dump` adds track channel and tempo map.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Python 3 stdlib oracle

**Primary Dependencies**: mg_core (TimeMap::tickToSeconds, meter map), MG-263 grid, MG-261 style table

**Storage**: none

**Testing**: QtTest `test_metric_groove`; `oracle.metric_families`; `core.metric_baseline`; `benchmark.round1_baseline`

**Target Platform**: Windows x64 native

**Project Type**: core library

**Performance Goals**: O(parts^2 x onsets log onsets); reference song well under 1 s Debug

**Constraints**: baseline byte-identical; deterministic; no Qt; no copied code

**Scale/Scope**: 5 metrics; registry 74 -> 79; style table + 20 genre rows

## Constitution Check

| Principle | Status |
|---|---|
| I, II, III | Pass |
| IV | Not affected |
| V Test-first | Pass: red build to `.autonomy/evidence/MG-264/red-phase-build.log`; oracle extension |
| VI Honest quality | Pass: descriptors; genre ranges labelled uncalibrated conventions; no groove/pleasure claim (S020, S024, S025) |
| VII Provenance | Pass: Janata et al. 2012 (S025, shared-pulse coherence decision), Witek et al. 2014 (S020), Madison 2006 (S024) cited; independent implementation |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/analysis/metric_registry.h  # + computeGrooveDescriptors
src/analysis/metric_groove.cpp                  # new
src/analysis/metric_rhythm.cpp                  # export grid helper (no behaviour change)
src/analysis/metric_families.h                  # + grooveSpecs, computeGrooveMetrics, grid helper declaration
src/analysis/metric_style.cpp                   # + genre targets
src/analysis/metric_registry.cpp                # append family
tests/tools/metric_tool.cpp                     # dump: track channel, tempos (additive)
tests/unit/test_metric_groove.cpp               # new
tests/oracles/metric_family_oracle.py           # + groove section
docs/metrics/*                                  # regenerated + round2-families.md groove section
```

## Complexity Tracking

None.
