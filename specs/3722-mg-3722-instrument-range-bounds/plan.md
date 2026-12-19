# Implementation Plan: instrument range bounds and role mapping for the range check

**Branch**: `feat/mg-3716-3718-v4-gates` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3722-mg-3722-instrument-range-bounds/spec.md`

## Summary

The range family of the target check stops asking the instrument catalogue (role word plus program) for bounds. A
program-indexed table of range families (bounds or open, with the spec's cited sources) gives each non-drum lane its
bounds; the role word is kept only for the role diagnostic. One function returns the lane's range record, used by the
fault list, by MG-3721's per-lane summary and by a new read-only `target lanes` report for the census.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)

**Primary Dependencies**: mg_core only (analysis); no Qt

**Storage**: N/A (reads chart or MIDI and the rules file)

**Testing**: CTest `analysis.range_bounds_program` (mg_core_tests `v4_target_check range_bounds`), `cli.target_lanes`
(CLI smoke over a planted MIDI); existing `analysis.fault_*`, `cli.fault_check` and `cli.target_*` as guards

**Target Platform**: Windows x64 of record; Linux and macOS development platforms

**Project Type**: library + CLI

**Performance Goals**: table lookup per lane; negligible

**Constraints**: Qt-free core; deterministic; the instrument catalogue (theory) and its readers unchanged

**Scale/Scope**: v4_target_faults.cpp, v4_target.h, target_cli.cpp, one test case, one CLI test, docs/cli line

## Constitution Check

- I. Native toolchains: C++ and CMake only. Pass.
- II. Local-first, deterministic core: a static table; `target lanes` reads files and writes nothing. Pass.
- III. Modular engines: confined to `mg::analysis::target`; theory catalogue untouched. Pass.
- IV. Verified MIDI correctness: planted bound edges per family. Pass.
- V. Proportionate verification: targeted tests; readers outside the change listed as unchanged. Pass.
- VI. Honest quality claims: bounds cite sources; the score change is reported as v1 before/after, no quality claim. Pass.
- VII. Provenance and license: synthetic tests; the census is counts only. Pass.

Post-design re-check: unchanged, all pass.

## Project Structure

### Documentation (this feature)

```text
specs/3722-mg-3722-instrument-range-bounds/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/target-lanes.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/analysis/v4_target.h   # RangeFamily, LaneReport, rangeFamilyFor, laneReports
src/analysis/v4_target_faults.cpp          # program table; rangeBounds uses it; role diagnostic in fault detail
src/cli/target_cli.cpp                     # `target lanes`
tests/analysis/v4_target_check.cpp         # case range_bounds
tests/analysis/CMakeLists.txt              # analysis.range_bounds_program
tests/cli/CMakeLists.txt                   # cli.target_lanes
docs/cli/README.md                         # one line for target lanes
```

**Structure Decision**: existing layout; no new source files.

## Complexity Tracking

None.
