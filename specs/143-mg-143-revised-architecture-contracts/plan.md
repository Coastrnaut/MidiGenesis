# Implementation Plan: MG-143 Revised architecture contracts

**Branch**: `main` (spec dir `143-mg-143-revised-architecture-contracts`) | **Date**: 2026-11-30 | **Spec**: [spec.md](spec.md)

## Summary

`docs/architecture/dependency-rules.json` defines layers — `core` (src+include for core, midi, theory,
generators, ai, analysis, evolution, export, mgl, orchestration), `service` (qt), `toolservice` (mcp),
`studio` (gui), `cli` (cli) — with include rules (forbidden header patterns per layer) and link rules
(forbidden libraries per target), each citing an ADR. `scripts/arch_check.py` (stdlib, `python -I`)
scans `#include` directives (comments/strings stripped) and `target_link_libraries(...)` statements in
all CMakeLists.txt files, validates ADR files (`docs/architecture/adr/*.md`: Status Accepted, Context,
Decision, Consequences, Rules), and reports `ARCH <rule> <file|target> <dependency>`. Tested by
`tests/scripts/test_arch_check.py` (clean temp tree + 6 seeded violations + ADR defects); CTest
`governance.architecture` and `governance.architecture_negative` run in every preset.

## Technical Context

**Language/Version**: Python 3.12 stdlib; Markdown ADRs; JSON rules

**Primary Dependencies**: none

**Storage**: `docs/architecture/dependency-rules.json`, `docs/architecture/adr/`

**Testing**: unittest via CTest (also in the Qt-free core preset)

**Target Platform**: Windows 11 x64 (portable script)

**Project Type**: governance tooling

**Performance Goals**: full scan < 5 s

**Constraints**: rules for modules that do not exist yet are inert until they appear

**Scale/Scope**: ~300 source files, 6 ADRs, ~12 rules

## Constitution Check

| Principle | Gate | Status |
|---|---|---|
| II Offline Qt-free core | rules forbid Qt/network includes and Qt links in core and CLI | PASS |
| III Modular engines | layer rules encode dependency directions | PASS |
| V Test-first | negative tests written and failing first | PASS (planned) |

Post-design re-check: PASS.

## Project Structure

```text
docs/architecture/dependency-rules.json
docs/architecture/adr/0001-qt-free-network-free-core.md
docs/architecture/adr/0002-mgl-in-core.md
docs/architecture/adr/0003-orchestration-state-in-core.md
docs/architecture/adr/0004-provider-transport-in-service-layer.md
docs/architecture/adr/0005-mcp-tool-service-process.md
docs/architecture/adr/0006-cli-and-studio-composition.md
docs/architecture/boundaries.md (updated)
scripts/arch_check.py, tests/scripts/test_arch_check.py, tests/CMakeLists.txt
```

**Structure Decision**: governance tooling next to the other `governance.*` checks.

## Complexity Tracking

No violations.
