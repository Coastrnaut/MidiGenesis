# Implementation Plan: Validity studio commands: metamorphic, levels and matrix

**Branch**: `feat/mg-708-722-stats-validity` | **Date**: 2026-12-06 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/722-mg-722-validity-studio-commands-metamorphic-levels-and/spec.md` (MG-722, R6-139)

## Summary

One new studio handler file `src/cli/studio_validity.cpp` (collected by the studio_*.cpp rule of
src/cli/studio_sources.cmake) registers three rows, `validity metamorphic`, `validity levels`, `validity matrix`,
through `addValidityCommands(Registry&)` called from `addBuiltinCommands`. `metamorphic` loops the requested metrics and
relations over `pbt::registryMetric` + `pbt::runProperty` (MG-711) and writes counterexamples through
`pbt::counterexampleFiles` and `Invocation::writeOutput`; `--component canary` uses a new core function
`pbt::canaryMetric()` (the R6-137 planted bug, moved beside the harness so the CLI never links test code). `levels`
calls `plantConstruct` (MG-717) per construct and level and computes `computeAllMetrics` on each piece; `matrix`
computes `computeAllMetrics` on the head. The run manifest comes from `mg::thisBuild()` and `metricRelationsSha256()`.
New options (`--metrics`, `--relation`, `--component`, `--cases`, `--construct`, `--levels`) are copied into params by
`studio_core.cpp`'s word-form parser; everything else (envelope, exit table, request form, output-file rules) is
MG-662/MG-684 unchanged. Three cmake -P tests drive `midigenesis_ws`.

## Technical Context

**Language/Version**: C++20 (MSVC), CMake; cmake -P scripts for the CLI tests

**Primary Dependencies**: mg_core (analysis: metamorphic_harness.h, metric_registry.h, transform_suite.h;
core/build_provenance.h), mg_studio_cli (studio_core.h registry, envelope, writeOutput)

**Storage**: none; optional counterexample files under `--out DIR`

**Testing**: `cli.r6_validity_metamorphic`, `cli.r6_validity_outcomes`, `cli.r6_validity_batch` (tests/cli/CMakeLists.txt,
scripts under tests/cli/studio/validity/); `governance.*` catalog/audit checks after regeneration

**Target Platform**: Windows x64 (midigenesis_ws and midigenesis_studio_core hosts)

**Project Type**: CLI command family in the existing studio library

**Performance Goals**: the tests' runs (two metrics x one relation x 20 cases; canary 200 cases; levels of one
construct; matrix of a fixture song) each under 30 s Release

**Constraints**: offline; deterministic bytes; no clock, path or machine data in the result; mg_core stays Qt-free;
`if constexpr` for constant conditions

**Scale/Scope**: about 110 registered metrics x 9 relations for E41 (`--metrics all`, the runner's own case count)

## Constitution Check

| Principle | Status | How |
|-----------|--------|-----|
| I Native Windows toolchain | PASS | C++/CMake only; tests are cmake -P |
| II Offline deterministic core | PASS | seeded harness; canary metric in mg_core has no Qt, no I/O |
| III Modular engines | PASS | one command table; harness, relations and planting reused, nothing re-implemented |
| IV Verified MIDI correctness | PASS | counterexample SMF from the existing writer |
| V Test-first | PASS | the three CLI tests are written before the handler |
| VI Honest quality | PASS | incomplete vs pass distinguished; known-change/undeclared reported not checkable, never passed |
| VII Provenance/privacy | PASS | manifest names the build; no paths or times; preset left null with its source named |

Post-design re-check: PASS.

## Design

- `include/midigenesis/analysis/metamorphic_harness.h` + `src/analysis/metamorphic_harness.cpp`: add
  `MetricUnderTest canaryMetric()` (id `canary.mean_pitch`, invariant under transpose, tolerance 1e-9, reason "harness
  self-check: reads absolute pitch, so transposition must break it"). Tests keep their own copy (MG-711 untouched).
- `src/cli/studio_validity.cpp`: list parsing (comma split, trim, dedupe, `all`), validation to `studio.usage.metric`,
  `studio.usage.relation`, `studio.usage.component`, `studio.usage.construct`, `studio.usage.level`,
  `studio.usage.cases` (all `studio.usage.*` -> exit 2 by the existing prefix rule); ordering by registry / key /
  construct order; outcome rules of the spec; manifest builder.
- `studio_commands.cpp` + `studio_core.h`: declare and call `addValidityCommands`.
- `studio_core.cpp`: copy `metrics`, `relation`, `component`, `cases`, `construct`, `levels` options into params
  (strings; `cases` parsed by the handler so `--cases x` is a usage error, not a schema error with a different code).
- Catalog: params schema (closed object), output schema, outcomes `pass|violations|incomplete` (matrix:
  `pass|incomplete`), side effect `read`, examples with exit codes 0 and 2; `songOptional` for metamorphic.
- Regenerate: docs/lab/reference/cli/command-catalog.md, the studio action audit (coverage-map.json rows for the three
  commands), count markers.

## Project Structure

```text
include/midigenesis/analysis/metamorphic_harness.h   (+ canaryMetric)
src/analysis/metamorphic_harness.cpp                 (+ canaryMetric)
src/cli/studio_validity.cpp                          (new)
src/cli/studio_commands.cpp, studio_core.h, studio_core.cpp
tests/cli/studio/validity/r6_validity_{metamorphic,outcomes,batch}.cmake   (new)
tests/cli/CMakeLists.txt
tests/cli/studio/audit/coverage-map.json
```

## Complexity Tracking

None.
