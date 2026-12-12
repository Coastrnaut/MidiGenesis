# Implementation Plan: Band scope stated when whole-piece bands meet single-role targets

**Branch**: `feat/mg-1232-1272-lab` (spec folder `specs/1272-mg-1272-band-scope-stated-when-whole-piece-bands-meet-single-role-ta`) | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1272-mg-1272-band-scope-stated-when-whole-piece-bands-meet-single-role-ta/spec.md`

## Summary

Add the shared rule `labBandScope(origin, material)` to the lab header: scope `whole_piece` for `calibrated:*`
origins, `as_stated` otherwise; `warn` exactly when the scope is `whole_piece` and the material is one role (material =
optional role; nullopt = whole song). `runLabCycle` records, per calibrated target, one warning per distinct candidate
role of the cycle (in practice the brief's role). Report: `scope` on every JSON target, `scopeWarnings` list, a `Scope`
column in the Markdown targets table and one `Warning:` line per warning. Committed cycles regenerated once for the
group. `lab_tool band-scope ROOT` replays c02, c03, c01 (warnings for bass, drums, lead), c04 (no warning), checks the
whole-song rule (no warning), and detects the planted defects "bass only" and "warn on every run"; CTest
`catalog.lab_band_scope`.

## Technical Context

**Language/Version**: C++20 (mg_core, Qt-free)

**Primary Dependencies**: MG-273 calibrated bands (origin `calibrated:<style>` already recorded per target)

**Storage**: committed cycle reports regenerated (shared with MG-1261/1262/1265)

**Testing**: CTest `catalog.lab_band_scope`; `catalog.discovery_lab`

**Target Platform**: Windows x64 of record; Linux and macOS CI

**Project Type**: lab report change plus test tool command

**Performance Goals**: none (pure rule)

**Constraints**: values, ranks, success and promotion unchanged; MCP tools unchanged (clarification 1)

**Scale/Scope**: one rule, two report fields, one Markdown column and lines, one tool command, one CTest entry

## Constitution Check

| Principle | Status | Note |
|---|---|---|
| I Native toolchains | PASS | C++20 |
| II Deterministic core | PASS | pure rule |
| V Test-first evidence | PASS | two planted defects |
| VI Honest claims | PASS | states the band/material mismatch instead of implying comparability |

## Project Structure

```text
include/midigenesis/generators/discovery_lab.h   # LabBandScope, labBandScope(); LabReport.scopeWarnings
src/generators/discovery_lab.cpp                 # rule, recording, JSON, Markdown
tests/tools/lab_tool.cpp                         # band-scope command
tests/catalog/CMakeLists.txt                     # catalog.lab_band_scope
```

**Structure Decision**: rule in the lab header so whole-song outputs (MCP evaluation) can adopt it later.

## Phase outputs

[research.md](research.md), [data-model.md](data-model.md), [contracts/band-scope.md](contracts/band-scope.md), [quickstart.md](quickstart.md)

## Post-design Constitution Check

Unchanged, all PASS.

## Complexity Tracking

None.
