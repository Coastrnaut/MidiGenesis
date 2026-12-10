# Implementation Plan: Dynamics curve and articulation

**Branch**: `round8/mg-1063-1067-rhythm` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1064-mg-1064-dynamics-curve-articulation/spec.md`

## Summary

Two copy-on-success composition transforms beside the MG-1063 guide (`rhythm_guide.h`): a piecewise-linear velocity
curve over named unlocked tracks (locked tracks refused, locked notes skipped, zero-velocity notes refused) and a
staccato/legato duration transform over one track and span with the documented overlap policy (never between equal
pitches, never past the span end, starts and pitches fixed). An independent articulation oracle in the analysis layer
(`rhythm_relationship.h`) compares before/after notes and reports hanging notes, boundary drift and non-positive
durations. Existing expression/humanize code is reused only as a reference; its outputs and every default path are
unchanged (no existing caller is rewired in this slice).

## Technical Context

**Language/Version**: C++20 (MSVC record; GCC/Clang dev)

**Primary Dependencies**: mg_core core (score, time), generators (rhythm_guide), analysis (findings record not needed:
the oracle returns its own violation list)

**Storage**: N/A

**Testing**: new `dynamics_articulation_check` (`core.dynamics_articulation`), hand values; `core.rhythm_guide` and the
MG-1063 parity pins as regression guard

**Target Platform**: Windows x64 (record), Linux/macOS (dev)

**Project Type**: library

**Performance Goals**: O(n log n) per track (sort by start)

**Constraints**: Qt-free, offline, deterministic, copy-on-success, no default output change

**Scale/Scope**: rhythm_guide.h/.cpp and rhythm_relationship.h/.cpp extended; 1 new test + cmake fragment

## Constitution Check

| Principle | Check | Status |
|---|---|---|
| I Native toolchains | Plain C++20 | PASS |
| II Offline deterministic core | Pure functions, no I/O | PASS |
| III Modular engines | New opt-in transforms; no existing route changed | PASS |
| IV Verified MIDI correctness | Velocities 1..127, durations >= 1, no same-pitch overlap, oracle | PASS |
| V Test-first evidence | Hand values and planted faults written first | PASS |
| VI Honest quality | No audible-quality claim; listening is POP-06 | PASS |
| VII Provenance | General articulation practice; original rules | PASS |
| Studio durable composition | Copy-on-success; locked material never edited | PASS |

Post-design re-check: PASS.

## Project Structure

```text
specs/1064-mg-1064-dynamics-curve-articulation/  plan.md research.md data-model.md quickstart.md contracts/expression.md
include/midigenesis/generators/rhythm_guide.h     # + VelocityCurve, applyVelocityCurve, ArticulationRequest, applyArticulation
src/generators/textures/rhythm_guide.cpp          # implementations
include/midigenesis/analysis/rhythm_relationship.h# + ArticulationViolation, articulationOracle
src/analysis/rhythm_relationship.cpp              # oracle (no call into the transforms)
tests/core_standalone/dynamics_articulation_check.cpp, tests/dynamics_articulation.cmake
```

**Structure Decision**: same files as the plan entry (rhythm_guide.*); bass_interaction.* needs no change for this
slice (recorded: the plan entry's file list was an upper bound).

## Complexity Tracking

None.
