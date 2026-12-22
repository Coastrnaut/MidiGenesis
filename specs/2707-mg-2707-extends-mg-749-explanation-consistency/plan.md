# Implementation Plan: MG-2707 reclassified-bar explanation in the critique round record

**Branch**: `feat/r7-g060-evaluation` (feature `2707-mg-2707-extends-mg-749-explanation-consistency`) | **Date**: 2026-12-22 |
**Spec**: [spec.md](spec.md)

## Summary

A pure function in the MG-749 consistency module compares the critic's bar slices of two versions and returns the bars
whose flag changed while their local value stayed within 0.005, with the typical bar value (the song reference) of both
versions. The MG-374 durable loop calls it for every new round (before vs measured version) and stores the result as
optional record fields `reclassified` and `reclassified_total`, written only when non-empty.

## Technical Context

**Language/Version**: C++20 (MSVC of record; GCC/Clang on Linux and macOS)

**Primary Dependencies**: mg_core analysis (localizeMetric, typical bar value), orchestration (critic default metrics,
durable loop, MGL transactions)

**Storage**: the workspace event log (append-only round events, unchanged schema id mg.critique.round/1 with optional fields)

**Testing**: `backlog.r8_434.ac01` = `mg_core_tests mg2707_reclassified_check ac01`; regressions
`core.durable_critique_standalone`, `core.r6_critique_consistency`

**Target Platform**: Windows x64 (record), Linux x64, macOS arm64

**Project Type**: library (Qt-free core)

**Performance Goals**: one extra localisation pass of the critic metrics per round (two versions); no measurable change in
the loop's test time

**Constraints**: records without reclassification byte-identical; older records load; no metric/CHART change; offline

**Scale/Scope**: two headers, two sources, one check program, one CMake block

## Constitution Check

| Principle | Check | Result |
|-----------|-------|--------|
| I Native toolchains | C++20 | pass |
| II Offline deterministic core | pure function; no network; Qt-free | pass |
| III Modular / safe | optional record fields; no decision changes | pass |
| IV Verified MIDI | transactions applied as the loop already does | pass |
| V Proportionate verification | one ac test with planted faults | pass |
| VI Honest quality | measured values only; fixed explanation, no judgement | pass |
| VII Provenance | inline original MGL fixture | pass |

Post-design re-check: pass.

## Project Structure

### Documentation (this feature)

```text
specs/2707-mg-2707-extends-mg-749-explanation-consistency/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/round-record-reclassified.md
├── checklists/requirements.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/critique_check_consistency.h   # ReclassifiedBar, reclassifiedBars()
src/orchestration/critique_check_consistency.cpp
include/midigenesis/orchestration/durable_critique.h             # record fields
src/orchestration/durable_critique.cpp                           # compute per round; JSON write/read
tests/core_standalone/mg2707_reclassified_check.cpp
tests/core/CMakeLists.txt                                        # backlog.r8_434.ac01
```

**Structure Decision**: the comparison sits beside MG-749's compareSlices (same keys and precision); the loop only stores it.

## Complexity Tracking

None.
