# Implementation Plan: 7/8 2+2+3 through additiveMeter

**Branch**: `round8/mg-1063-1067-rhythm` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

## Summary

Add a deterministic additive drum pattern unit and an additive accent groove beside the MG-1063 guide
(`rhythm_guide.h`), both built on the existing `additiveMeter` helper, with a per-bar meter check that refuses instead
of falling back to 4/4. No existing drum style or strategy changes.

## Technical Context

**Language/Version**: C++20 (MSVC record; GCC/Clang dev)
**Primary Dependencies**: mg_core generators (additiveMeter in rhythm_arrangement.cpp, gm drum pitches), core time map
**Storage**: N/A
**Testing**: `additive_meter_check` (`core.additive_meter`), hand rhythm fixture; `core.rhythm_guide` parity pins
**Target Platform**: Windows x64 record; Linux/macOS dev
**Project Type**: library
**Performance Goals**: linear in bars x units
**Constraints**: Qt-free, deterministic (no random stream), no default output change
**Scale/Scope**: rhythm_guide.h/.cpp extended; 1 test + cmake fragment

## Constitution Check

| Principle | Check | Status |
|---|---|---|
| I Native toolchains | Plain C++20 | PASS |
| II Offline deterministic core | No randomness, no I/O | PASS |
| III Modular engines | New unit; existing styles untouched | PASS |
| IV Verified MIDI correctness | Exact tick fixture; loop length check | PASS |
| V Test-first evidence | Hand fixture first | PASS |
| VI Honest quality | No listening claim | PASS |
| VII Provenance | Additive rhythm practice (general); original rules | PASS |

Post-design re-check: PASS.

## Project Structure

```text
include/midigenesis/generators/rhythm_guide.h   # + AdditiveDrumSpec, additiveDrumPattern, applyAdditiveAccents
src/generators/textures/rhythm_guide.cpp        # implementations (call additiveMeter)
tests/core_standalone/additive_meter_check.cpp, tests/additive_meter.cmake
```

**Structure Decision**: the plan entry's "drum pattern units" live in the same textures file as the guide so MG-1067
has one header for odd-meter rhythm.

## Complexity Tracking

None.
