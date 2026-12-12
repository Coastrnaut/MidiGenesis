# Implementation Plan: Anytime record counts regression refusals per iteration

**Branch**: `feat/mg-1230-1257-ranking-auto` | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1257-mg-1257-anytime-record-counts-regression-refusals-per-iteration/spec.md`

## Summary

`AnytimeRecord` (MG-761) gains `regressionsRefused`. The loop's record step (one record per iteration, written after the
iteration's steps exist) counts the iteration's `recheck` steps whose code is `orch.recheck.broken` (MG-758). The JSON
key `regressions_refused` is added to the record and to the studio curve points (`curveJson`, read by `studio auto
curve` from the run-end summary). Loop behaviour is unchanged.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core `src/orchestration/autonomy/autonomy_loop.cpp` + `include/midigenesis/orchestration/autonomy_loop.h`;
mg_studio_cli `src/cli/studio/studio_auto.cpp`

**Storage**: the decision log's run-end summary (curve) gains the key; hash chain unchanged in form

**Testing**: `core.r8_auto_regressions_refused` (tests/r6/autonomy/stop/regressions_refused_check.cpp, mock scripts
breaking_repair.json and regressing_repair.json); `cli.r8_auto_regressions_refused` (tests/r6/autonomy/cli/auto_regressions_refused.cmake);
regression `core.r6_auto_anytime_curve`, `core.r6_auto_stop_rules`, `cli.r6_auto_*`

**Target Platform**: Windows x64 (record), Linux/macOS dev

**Project Type**: library + CLI

**Performance Goals**: a scan of the run's steps per record (tens of steps)

**Constraints**: Qt-free core; mock/offline only; no change to selection, staging or stop

**Scale/Scope**: 3 source files, 2 checks

## Constitution Check

- I C++/CMake PASS. II Qt-free, deterministic, offline PASS. III additive field PASS. V planted refusal run plus
  key-removed planted failure PASS. VI a count of refusals, no quality claim PASS. Autonomy rules unchanged PASS.

Post-design re-check: PASS.

## Project Structure

### Documentation (this feature)

```text
specs/1257-mg-1257-anytime-record-counts-regression-refusals-per-iteration/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/curve-point.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/autonomy_loop.h   # AnytimeRecord::regressionsRefused
src/orchestration/autonomy/autonomy_loop.cpp        # count in the record step, toJson key
src/cli/studio/studio_auto.cpp                      # curveJson key
tests/r6/autonomy/stop/regressions_refused_check.cpp
tests/r6/autonomy/cli/auto_regressions_refused.cmake
tests/core/CMakeLists.txt, tests/cli/CMakeLists.txt
```

**Structure Decision**: extend the MG-761 record in place.

## Complexity Tracking

None.
