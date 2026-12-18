# Implementation Plan: MG-3615 · F08 Parameter contracts

**Branch**: `speckit/f-catalogue-b` (built on `feat/f04-f09-catalogue`) | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/3615-mg-3615-mgchart-parameter-contracts/spec.md`

## Summary

One audited unit table (src/generators/catalog_units.inc, read through `paramUnit()` in catalog_metadata.cpp) gives
every catalogue parameter its unit, with per-strategy overrides. The test tool `catalog_verify_tool params` (ctest
catalog.f08_params) drives every enabled strategy's parameters through the generator run, the user-facing
`checkParamValue` and, for profiles, `editPerformance`, and probes every MCP morph policy key against the native
`applyPolicy`. The clarified per-parameter effect file tests/catalog/parameter-contracts.tsv (FR-007a) is derived by
the same tool and checked fresh by the same test. The first part is built and gated (20261217T051341Z); the effect
file is the remaining work found while writing this spec.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets), Qt-free core (`mg_core`)
**Primary Dependencies**: mg_core generator registry, performance editor, MCP policy schema header (header-only, no Qt)
**Storage**: committed text files under tests/catalog (metadata.json, parameter-contracts.tsv)
**Testing**: CTest `catalog.f08_params`, `catalog.f10_metadata` (units), registered in tests/catalog/CMakeLists.txt
**Target Platform**: Windows x64 of record; Linux and macOS CI
**Project Type**: native library plus test tool
**Performance Goals**: the params check stays inside its 600 s ctest timeout (~1,600 strategy cases plus 3 runs per parameter for the effect file)
**Constraints**: deterministic (fixed seed 2026), synthetic fixtures only, no generator output or fixture hash change
**Scale/Scope**: 292 registered strategies, 177 parameters, ~90 policy probes

## Constitution Check

| Principle | Verdict |
|---|---|
| I Native toolchains | Pass: C++/CMake/CTest only, no new Python. |
| II Offline, deterministic core | Pass: Qt-free, fixed seed, no I/O in mg_core; the tool reads and writes only tests/catalog. |
| III Modular engines | Pass: the table is data beside the registry; no engine changes. |
| IV Verified MIDI correctness | Pass: generator output and fixture hashes unchanged (SC-005). |
| V Proportionate verification | Pass: one targeted test, one committed derived file checked fresh. |
| VI Honest quality | Pass: "no observable effect" and MG-621 divergences are reported, never counted as agreement. |
| VII Provenance and privacy | Pass: no private chart, song or MIDI data read. |

Post-design re-check: unchanged, all pass.

## Project Structure

### Documentation (this feature)

```text
specs/3615-mg-3615-mgchart-parameter-contracts/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/parameter-contracts.md
└── checklists/
```

### Source Code (repository root)

```text
src/generators/catalog_units.inc        audited unit table (per name, per-strategy overrides)
src/generators/catalog_metadata.cpp     paramUnit(); metadata check fails on "unspecified"
include/midigenesis/generators/catalog_metadata.h
tests/tools/catalog_verify_tool.cpp     params [OUT.tsv] [ROOT [--write]]: agreement cases, policy probes, effect file
tests/catalog/CMakeLists.txt            catalog.f08_params (ROOT argument added for the freshness check)
tests/catalog/parameter-contracts.tsv   committed per-parameter contract and effect rows (new)
src/mcp/tools/performance_policy_schema.h   MCP policy schema read by the probes
```

**Structure Decision**: keep everything in the existing catalogue tool and test area; MG-3616 (matrix) shares the tool.

## Complexity Tracking

No constitution violations.
