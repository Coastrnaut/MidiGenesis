# Implementation Plan: Mark seed-insensitive strategies

**Branch**: `feat/mg-1232-1272-lab` (spec folder `specs/1262-mg-1262-mark-seed-insensitive-strategies`) | **Date**: 2026-12-12 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1262-mg-1262-mark-seed-insensitive-strategies/spec.md`

## Summary

Add `measureSeedSensitivity(registry, id, input)` to the generator catalog (declared in `generators/math.h` beside the
other catalog fixture helpers, defined in `catalog.cpp`): runs the strategy with `RandomStream(1)` and `RandomStream(2)`
and answers true, false or unknown (nullopt) when either run is refused. `midigenesis catalog <id>` prints
`seed_sensitive=...` after the seed-policy lines (catalog fixture input). `runLabCycle` measures every strategy of the
cycle once on its default-parameter candidate input and the report gains `seedSensitivity` (JSON) and a
"Seed-insensitive strategies" line (Markdown). Tests: `cli.catalog_seed_sensitive` (describe output for
`catalan_contour` and `contour_arch`) and `catalog.lab_seed_sensitive` (`lab_tool seed-sensitive`: real routine on both
strategies and on a planted seed-blind strategy; an always-true stand-in must be reported as a defect).

## Technical Context

**Language/Version**: C++20 (mg_core Qt-free; CLI `midigenesis`)

**Primary Dependencies**: GeneratorRegistry, catalog fixture input, catalog fingerprint, MG-253 seed policy

**Storage**: committed cycle reports regenerated (shared with MG-1261/1265/1272)

**Testing**: CTest `cli.catalog_seed_sensitive`, `catalog.lab_seed_sensitive`; existing `cli.catalog_describe_limits`, `catalog.discovery_lab`

**Target Platform**: Windows x64 of record; Linux and macOS CI

**Project Type**: library routine, CLI line, lab report field

**Performance Goals**: two extra runs per strategy per cycle (at most 64 runs per cycle)

**Constraints**: declared seed policy unchanged; MCP `generator.describe` unchanged (pinned schema)

**Scale/Scope**: one routine, one CLI line, two report fields, two CTest entries

## Constitution Check

| Principle | Status | Note |
|---|---|---|
| I Native toolchains | PASS | C++20 |
| II Deterministic core | PASS | fixed seeds 1 and 2, fixed inputs |
| III Modular engines | PASS | no change to strategies or registry contents |
| V Test-first evidence | PASS | planted seed-blind strategy and always-true defect |
| VI Honest claims | PASS | a two-seed measurement, stated as such |

## Project Structure

```text
include/midigenesis/generators/math.h            # measureSeedSensitivity declaration
src/generators/catalog.cpp                       # definition
src/cli/main.cpp                                 # cmdCatalog: seed_sensitive line
src/generators/discovery_lab.cpp (+ .h)          # LabReport.seedSensitivity, JSON, Markdown
tests/tools/lab_tool.cpp                         # seed-sensitive command
tests/catalog/CMakeLists.txt, tests/cli/CMakeLists.txt   # CTest entries
```

**Structure Decision**: one routine in the catalog layer used by both the CLI and the lab.

## Phase outputs

[research.md](research.md), [data-model.md](data-model.md), [contracts/seed-sensitivity.md](contracts/seed-sensitivity.md), [quickstart.md](quickstart.md)

## Post-design Constitution Check

Unchanged, all PASS.

## Complexity Tracking

None.
