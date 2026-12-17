# Implementation Plan: Song factory brief builder and brief pool (MG-3653)

**Branch**: `feat/mg-3653-factory-core` | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)

## Summary

This feature adds a Qt-free factory brief module to the core (namespace `mg::factory`). It does four things:

- It builds a full `mg.factory.brief/1` from a typed request and a seed, keeping the given fields and deriving the rest with a portable splitmix64 generator.
- It writes seeded pools (`mg.factory.pool/1`).
- It checks pools, reporting problems with five codes.
- A new `midigenesis factory brief|pool|check-pool` command exposes all of it.

Lanes, modes and scales are reused from the MG-3602 profiles (`mg::ai::brief`).

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, AppleClang)
**Primary Dependencies**: mg_core only: `core/json.h` (canonical dump), `core/project.h` (sha256Hex), `ai/brief.h` (profiles, scaleOf), `mgl/chart.h` (dialect lanes)
**Storage**: JSON files (pool); stdout for a single brief
**Testing**: CTest, with `core.factory_brief` (mg_core_tests program) and `cli.factory_pool` (CMake script)
**Target Platform**: Windows x64 (record), Linux and macOS (development)
**Project Type**: library plus CLI
**Performance Goals**: write and check 1000 briefs in under 10 s
**Constraints**: Qt-free core; std::stable_sort only; no platform random distributions; atomic writes; inputs at most 16 MiB
**Scale/Scope**: about 900 lines in the core, 250 in the CLI, 2 tests

## Constitution Check

| Principle | Status |
|-----------|--------|
| I Platforms (Windows record; Linux/macOS dev) | Pass: portable C++, no platform calls in the core |
| Qt-free core (mg_core never links Qt) | Pass: the module is in src/orchestration and uses only core, ai and mgl |
| Offline default, no outbound connections | Pass: no network and no model call |
| No copied music or corpora, no artist imitation | Pass: the word lists and templates are written for the product; a banned-name check covers titles and sentences |
| C++/CMake tooling, no new Python | Pass |
| Spec Kit for MG features | Pass: this folder |

## Project Structure

```text
include/midigenesis/orchestration/factory_brief.h   # new: types and API
src/orchestration/factory_brief.cpp                 # new: profile tables, rng, build, pool, check, JSON
src/cli/factory_cli.cpp                             # new: midigenesis factory brief|pool|check-pool
src/cli/main.cpp                                    # dispatch "factory", usage line
src/CMakeLists.txt                                  # add cli/factory_cli.cpp to the midigenesis executable
tests/core/test_factory_brief.cpp                   # new: core.factory_brief
tests/core/CMakeLists.txt                           # register core.factory_brief
tests/cli/factory_pool.cmake                        # new: cli.factory_pool
tests/cli/CMakeLists.txt                            # register cli.factory_pool
docs/cli/README.md                                  # factory paragraph
```

**Structure Decision**: one core module and one CLI file, following the judge_cli pattern. src/orchestration is globbed, so no CMake change is needed for the core file.

## Complexity Tracking

None.
