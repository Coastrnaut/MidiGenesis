# Implementation Plan: Announced lane backend switch (MG-1220)

**Branch**: `feat/mg-1220-1224-cli-lanes` | **Date**: 2026-12-11 | **Spec**: [spec.md](spec.md)

## Summary

Two mg_evidence commands in a new file tools/evidence/lane_switch.cpp, registered through `cliBackendCommands()`
(MG-1221's hook in commands.cpp, so no further shared edit): `lane-switch announce` (the checked, announced switch that
writes the attempt-2 specification, the marker and the lane log line) and `lane-switch guard` (the per-CLI-cell check
with the weekly usage stop). Multi-word command names follow the existing `build check` form. Tests are cmake -P scripts
over synthetic lanes in a temporary copy, in tests/evidence/cli_backend/lane_switch.cmake.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_evidence helpers (readBytes, atomicWrite, parseJson, dumps,
EvidenceError), `mg::sha256Hex` | **Storage**: files named on the command line only | **Testing**: CTest
`evidence.r8_lane_switch` (cmake -P, label evidence) | **Target Platform**: Windows, Linux, macOS | **Constraints**: no
process start, network, environment or credential reads (FR-010); every refusal writes nothing (FR-009) | **Scale**: about
300 lines

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchains | Pass: C++ and CTest |
| II Offline default | Pass: the step makes no connection; the lane launch stays in the driver |
| III No silent fallback | Pass: the switch is a logged, announced step that needs the protocol's advance naming (owner Q4) |
| V Test-first | Pass: one planted case per refusal plus the pass case |
| VII Privacy | Pass: key labels only, never key values; secret-like option values already refused by mg_evidence |

Post-design: pass.

## Dependency and divergence

MG-1215 (group C, `mg_real_run --backend cli`) is not built yet. The seam is the attempt-2 specification's `rerun_args`
(`--backend cli --attempt 2`), which the lane driver appends to its `mg_real_run` call once MG-1215 lands. No test starts
`mg_real_run`. Divergence note goes in tasks.md and the group report.

## Project Structure

```text
tools/evidence/lane_switch.cpp            (new; two Command factories)
tools/evidence/cli_backend.cpp            (cliBackendCommands() gains the two commands)
tools/evidence/cli_backend.h              (declarations)
tools/evidence/CMakeLists.txt             (source list)
tests/evidence/cli_backend/lane_switch.cmake, switch.cmake, fixtures/lane/*
```

## Complexity Tracking

None.
