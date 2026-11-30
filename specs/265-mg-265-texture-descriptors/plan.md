# Implementation Plan: MG-265 Texture descriptors

**Branch**: `worktree-agent-a44911bbfdb06deb1` | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

Add the `texture` family (7 descriptors) in Qt-free `src/analysis/metric_texture.cpp`, appended after
`groove`. An exact event sweep over pitched notes gives time-weighted distinct-pitch and octave-band counts
(polyphony mean/variance, register occupancy); distinct pitched onset ticks give sustained overlap; a beat
walk over the meter map (TimeMap) gives empty beat rate and active track count variance; per-bar onset
density per quarter note gives the density curve and its correlation with a mid-piece arch. Public API:
`computeTextureDescriptors(c)` and `textureDensityCurve(c)`. Advisory style ranges for four metrics are
appended to the style table (interpretation only). No change to `computeMetrics()`, `metricCatalog()` or the
composite.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Python 3 stdlib oracle

**Primary Dependencies**: mg_core (Composition, TimeMap::barToTick/ticksPerBar/ticksPerBeat), MG-257 registry helpers, MG-261 style table

**Storage**: none

**Testing**: QtTest `test_metric_texture`; `oracle.metric_families`; `core.metric_baseline`; `benchmark.round1_baseline`

**Target Platform**: Windows x64 native

**Project Type**: core library

**Performance Goals**: O(N log N) sweep plus O(beats + notes log notes); beats capped at 65,536; reference song well under 1 s Debug

**Constraints**: baseline byte-identical; deterministic; no Qt; no copied code (MusPy is MIT but only definitions are used, jSymbolic GPL not consulted for code)

**Scale/Scope**: 7 metrics; registry 79 -> 86; 12 style rows

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass: MSVC/CMake presets, no new dependency |
| II Offline deterministic core | Pass: pure function of the composition, no network, Qt-free (core-only preset builds it) |
| III Modular engines | Pass: new family file behind the existing registry hooks |
| IV MIDI correctness | Not affected |
| V Test-first | Pass: red build recorded to `.autonomy/evidence/MG-265/red-phase-build.log`; oracle extension |
| VI Honest quality | Pass: all seven are descriptors; directions state properties; ranges labelled uncalibrated; no perceptual voice-count claim |
| VII Provenance | Pass: MusPy (S030) polyphony/empty-beat concepts, jSymbolic (S031) texture feature list as coverage checklist, Huron 1989 (S061) as limitation only; independent implementation |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/analysis/metric_registry.h  # + computeTextureDescriptors, textureDensityCurve
src/analysis/metric_texture.cpp                 # new (picked up by the analysis module glob)
src/analysis/metric_families.h                  # + textureSpecs, computeTextureMetrics
src/analysis/metric_registry.cpp                # append family to registry and computeExtendedMetrics
src/analysis/metric_style.cpp                   # + 12 texture style rows
tests/unit/test_metric_texture.cpp              # new
tests/oracles/metric_family_oracle.py           # + texture section
docs/metrics/*                                  # regenerated + round2-families.md texture section
```

Migration: append-only; no fixture or schema change (`mg.metrics.v1` stays; new IDs only appended).

## Complexity Tracking

None.
