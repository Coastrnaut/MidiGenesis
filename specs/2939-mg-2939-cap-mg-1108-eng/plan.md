# Implementation Plan: Minor mode on unseen minor plans (MG-2939)

**Branch**: `feat/g-engines-6` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

Add CTest `core.r6_minor_mode_unseen`: a Qt-free program reads five synthetic minor plans, realises each over seeds 1..6
through the product's A2 plan-to-MGL realisation, measures raised-degree shares inside and outside the chords that contain
them, reads the MG-1054 notes-only key verdict and applies the plan's rule; it builds the fitness-ranked pool twice and
compares, and rejects four planted runs. The A2 realisation becomes callable for a plan
(`evo::bench::realisePlanThroughMgl`); `viaMgl` calls it, so no output changes.

## Technical Context

**Language/Version**: C++20, CMake presets
**Primary Dependencies**: mg_core (`ai::planFromJson`, the A2 realisation in src/evolution/comparative_benchmark.cpp,
`analysis::keyVerdictNotesOnly`, `offlineFitness`, SMF hashing)
**Storage**: committed `tests/r6/minor_mode/plans.json`
**Testing**: CTest `core.r6_minor_mode_unseen` (runner mg_core_tests)
**Target Platform**: Windows x64 of record; Linux and macOS CI
**Performance Goals**: under 120 s (5 plans x 6 seeds, plus one second pool build and one other-range build)
**Constraints**: Qt-free, offline, deterministic; synthetic plans; no golden change
**Scale/Scope**: one public function (a thin wrapper), one test program, one fixture

## Constitution Check

- II Offline deterministic core: mg_core only, fixed seeds; passes.
- IV/V Verification: planted runs prove the rules reject; passes.
- VI Honest quality: the mode-unknown allowance is limited to MG-1054's third_poor reading with the declared tonic; passes.
- VII Provenance: plans are original, no songs or artist names; passes.

Post-design re-check: unchanged.

## Project Structure

```text
include/midigenesis/evolution/comparative_benchmark.h   # declares realisePlanThroughMgl
src/evolution/comparative_benchmark.cpp                 # viaMgl -> realisePlanThroughMgl (same body)
tests/r6/minor_mode/minor_mode_check.cpp                # r6_minor_mode_unseen_check
tests/r6/minor_mode/plans.json                          # five plans with rules and seeds
tests/core/CMakeLists.txt                               # registration
```

## Complexity Tracking

None.
