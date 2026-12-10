# Implementation Plan: Plan-to-MGL realisation keeps the declared mode

**Branch**: `round8/mg-1054-1058-findings` | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/1108-mg-1108-plan-to-mgl-keeps-declared-mode/spec.md`

## Summary

The raised third in P001's A1/A2 realisation comes from the `ambient_texture` swell, which stacks a fixed major tenth
(0, 7, 16) on the chord root or key tonic. The swell's third is chosen from the sounding chord (major third first,
then minor), else from the key scale above the swell root (major first, then minor), else omitted. Major chords and
major keys keep 16 semitones, so their output is byte-identical. Tests: a `test_math` slot for the engine rule and a
CLI test for the FB-028 acceptance on P001 seed 2026.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets)
**Primary Dependencies**: mg_core (generators, theory); Qt Test for the unit slot; CMake script for the CLI test
**Storage**: none (the CLI test writes only its work folder under the build tree)
**Testing**: `test_math` (unit), `cli.r6_lab_arm_minor_mode` (new), touched areas (generators, MGL, lab CLI) and
`^(governance|docs)\.` through the test token
**Target Platform**: Windows x64 (runs of record); Linux/macOS builds unaffected (no platform code)
**Project Type**: desktop app + Qt-free core library
**Performance Goals**: no change (one extra chord/scale lookup per four-bar swell)
**Constraints**: mg_core stays Qt-free; deterministic RNG order unchanged; offline; no provider
**Scale/Scope**: one engine function, one unit slot, one CLI test, golden updates if any

## Constitution Check

| Principle | Check | Status |
|---|---|---|
| Qt-free core | change is in src/generators (mg_core), no Qt include | PASS |
| Determinism and fixture hashes | RNG draws unchanged; major output byte-identical; changed goldens listed (FR-007) | PASS |
| Offline default | lab arm runs offline; no provider, no `--provider` | PASS |
| Evidence honesty | acceptance measured on the real arm output; estimator gap reported, not tuned (Clarifications) | PASS |
| Holdout never touched | tuning prompt P001 only; no out/ read | PASS |
| No artist imitation, MIT | engine rule only | PASS |

## Project Structure

### Documentation (this feature)

```text
specs/1108-mg-1108-plan-to-mgl-keeps-declared-mode/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/ambient-swell.md
└── tasks.md (speckit-tasks)
```

### Source Code (repository root)

```text
src/generators/math_engines.cpp                 # generateAmbience: swell third rule (FR-001..FR-003)
tests/unit/test_math.cpp                        # slot ambienceKeepsMode (FR-006)
tests/cli/studio/lab/r6_lab_arm_minor_mode.cmake  # CLI acceptance (FR-005)
tests/cli/CMakeLists.txt                        # registers cli.r6_lab_arm_minor_mode beside cli.r6_lab_arm_key_report
```

**Structure Decision**: fix at the engine (Clarifications Q1); `viaMgl`, planToJson, migrateJson and mgl::compile are
unchanged (FR-004). No new files outside tests.

## Complexity Tracking

None.
