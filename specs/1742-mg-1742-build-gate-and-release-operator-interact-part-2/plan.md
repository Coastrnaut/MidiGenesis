# Implementation Plan: Build job limits in the CMake presets (MG-1742)

**Branch**: `feat/g-build-acnames` | **Date**: 2026-12-20 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/1742-mg-1742-build-gate-and-release-operator-interact-part-2/spec.md`

## Summary

Add CTest `backlog.cap_0272.ac02_job_limit_in_presets`: a `cmake -P` script that reads `CMakePresets.json` with
`string(JSON)`, resolves the job count of every `agent-` build preset (`jobs`) and test preset (`execution.jobs`, through
`inherits`), requires 8 for each, and runs the same check on two planted copies (one build limit removed, one test limit
set to 16), each of which must be refused. No preset or product change.

## Technical Context

**Language/Version**: CMake 3.25+ script mode (`string(JSON)` GET/LENGTH/TYPE/REMOVE/SET)
**Primary Dependencies**: none (no built target)
**Storage**: reads `CMakePresets.json`; writes nothing
**Testing**: CTest; pass line `job limits in presets: OK`; FATAL_ERROR on any problem
**Target Platform**: every host (reads a file only)
**Project Type**: test of the build configuration
**Performance Goals**: under 10 seconds (SC-003)
**Constraints**: offline; no build needed; host independent
**Scale/Scope**: one script (about 90 lines), one registration, two list rows

## Constitution Check

| Principle | Result |
|---|---|
| I Native toolchains: CMake only | pass |
| II Offline, Qt-free core: no network, no core change | pass |
| V Honest verification: planted negatives prove the check can fail; honesty entry for the pass-pattern script | pass |
| VI No unsupported claims: checks the presets, not wrapper behaviour | pass |

Post-design re-check: unchanged, pass.

## Project Structure

```text
specs/1742-mg-1742-build-gate-and-release-operator-interact-part-2/  spec, plan, research, data-model, quickstart, contracts/, checklists/, tasks
tests/cmake/preset_job_limits_test.cmake                      # new script
tests/build.cmake                                             # add_test registration
tests/governance/gate_core_step/core-step-dropped-tests.tsv   # dropped-list row (sorted)
tests/r6/end_user_paths/honesty-reasons.json                  # reviewed entry
```

**Structure Decision**: beside the other preset and build-option scripts in tests/cmake, registered in tests/build.cmake.

## Complexity Tracking

None.
