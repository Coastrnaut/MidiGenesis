# Implementation Plan: MG-2363 one-region exemption and per-route honesty checks

**Branch**: `feat/r7-g060-evaluation` (feature `2363-mg-2363-extends-mg-192-evaluation-tools`) | **Date**: 2026-12-22 |
**Spec**: [spec.md](spec.md)

## Summary

evaluate.diagnose gains an optional `exempt` region (bars or one section). Flagged slices that lie wholly inside it are
left out of the list and counted in `exempted`. The defaults are unchanged. A Qt-free check program drives the MCP
server in process: ac01 covers the exemption and the existing phrase findings, and ac02 runs one check per route over
the six evaluation routes.

## Technical Context

**Language/Version**: C++20 (MSVC of record; GCC/Clang on Linux and macOS)

**Primary Dependencies**: mg_mcp (evaluation tools over the workspace sessions), mg_core analysis (localizeMetric,
computeSymbolicMetrics); no Qt in the check program

**Storage**: temporary workspace folder for the planted MGL songs

**Testing**: `backlog.r8_090.ac01|ac02` = `mg_core_tests mg2363_evaluation_routes_check acNN`; regressions:
`test_mcp_evaluation`, `core.mcp_usability_standalone`, `mcp.stdio_*` interop goldens and the tool catalogue checks

**Target Platform**: Windows x64 (record), Linux x64, macOS arm64

**Project Type**: MCP server tool + library

**Performance Goals**: no measurable change; the exemption is one pass over the flagged list

**Constraints**: default output byte-identical; no metric or CHART change (decision 325); no provider; MCP catalogue
golden changes only by the new optional argument and result field

**Scale/Scope**: one tool file, one check program, one CMake block, the regenerated catalogue golden

## Constitution Check

| Principle | Check | Result |
|-----------|-------|--------|
| I Native toolchains | plain C++20 | pass |
| II Offline deterministic core | read-only tool, no network; core untouched | pass |
| III Modular engines / safe integrations | optional argument, read-only, validated input, typed refusal | pass |
| IV Verified MIDI correctness | invalid scores still refused before figures | pass |
| V Proportionate verification | two ac tests with route-level plants | pass |
| VI Honest quality | unknown never a number; no aesthetic claim, per route | pass |
| VII Provenance | synthetic MGL fixtures only | pass |

Post-design re-check: pass.

## Project Structure

### Documentation (this feature)

```text
specs/2363-mg-2363-extends-mg-192-evaluation-tools/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/diagnose-exempt.md
├── checklists/requirements.md
└── tasks.md
```

### Source Code (repository root)

```text
src/mcp/tools/evaluation_tools.cpp                     # diagnose: exempt parsing, filtering, exempted result; schema
tests/core_standalone/mg2363_evaluation_routes_check.cpp
tests/core/CMakeLists.txt                              # backlog.r8_090.ac01/ac02 (links mg_mcp)
tests/fixtures/mcp/interop/*                           # catalogue golden regenerated (CLASS=mcp)
```

**Structure Decision**: extend the MG-192 tool in place. The check program copies the small in-process server harness
of core_standalone/mcp_usability_check.cpp (no shared header is changed, so slot 3's MCP files stay untouched).

## Complexity Tracking

None.
