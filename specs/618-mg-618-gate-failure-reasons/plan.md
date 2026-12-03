# Implementation Plan: Gate failure reasons

**Branch**: `618-mg-618-gate-failure-reasons` (work branch `feat/mg-618-gate-reasons`) | **Date**: 2026-12-02 |
**Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/618-mg-618-gate-failure-reasons/spec.md`

## Summary

The hard gate (`mg::analysis::hardGate`, MG-077) already collects diagnostics but (a) checks ranges against the role's
default instrument whatever the PROGRAM, (b) stops at the first out-of-range note per track and does not name the range
source, and (c) its callers (`analyze`, the export quality report) print only the boolean. This plan resolves the
instrument from role + PROGRAM in the theory catalogue, lists every out-of-range note (capped per track with a summary),
names the instrument range, its source and any declared REGISTER, exposes a shared JSON reasons helper used by the CLI,
the export package and `mgl compile`, and adds `track` and `track_index` to MCP `evaluate.gate` diagnostics.

## Technical Context

**Language/Version**: C++20 (MSVC, /W4 /WX)
**Primary Dependencies**: mg_core only (theory, analysis, mgl); Qt only in the existing QtTest MCP suite
**Storage**: N/A (nothing persisted)
**Testing**: Qt-free core check `gate_reasons_check` (every preset incl. core-only), CLI CTest via
`tests/cli/mgl_expect.cmake`, QtTest `test_mcp_evaluation` extension, MCP interop fixture refresh
**Target Platform**: Windows x64
**Project Type**: native desktop application + CLI + MCP server sharing one core library
**Performance Goals**: gate stays linear in note count; output bounded by 33 reasons per track
**Constraints**: core stays Qt-free and network-free; outputs of passing songs unchanged
**Scale/Scope**: ~6 source files, 1 new test program, 2 MGL fixtures, CTest registrations

## Constitution Check

| Principle | Status |
|---|---|
| I Native Windows toolchain | Pass: C++/CMake presets only |
| II Local-first, offline, deterministic core | Pass: pure function of the score and config; no network; no Qt in theory/analysis |
| III Modular engines | Pass: catalogue lookup added beside `defaultInstrumentFor`; engines unchanged |
| IV Verified MIDI correctness | Pass: no MIDI writing change; gate only reports |
| V Test-first | Pass: red-phase log recorded before implementation (.autonomy/evidence/MG-618/) |
| VI Honest quality | Pass: reasons are factual diagnostics; no aesthetic claim |
| VII Provenance/privacy/license | Pass: no data leaves the process; MCP output adds only score-local names |
| Studio 2.0 durable workspace | Pass: read-only; no mutation path added |

Post-design re-check: unchanged (all pass).

## Project Structure

### Documentation (this feature)

```text
specs/618-mg-618-gate-failure-reasons/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/gate-reasons.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/theory/theory.h      # + RangeSource, ResolvedInstrument, instrumentForTrack()
src/theory/voice_counterpoint_instruments.cpp
include/midigenesis/analysis/analysis.h  # + DeclaredRegister, GateConfig fields, gateReasonsJson()
src/analysis/analysis.cpp                # hardGate range rework + reasons helper
src/cli/main.cpp                         # analyze: hardGateReasons on failure
src/cli/mgl_cli.cpp                      # mgl compile: gate with REGISTERs, prints reasons on failure
src/export/package.cpp                   # quality_report.json: hardGateReasons on failure
src/mcp/evaluation_tools.cpp             # evaluate.gate: track, track_index
tests/core_standalone/gate_reasons_check.cpp
tests/fixtures/mgl/gate/bass_d1.mgl, bass_e1.mgl
tests/CMakeLists.txt                     # registrations
tests/unit/test_mcp_evaluation.cpp       # MCP all-range-errors + track_index
tests/fixtures/mcp/interop/*.expected.jsonl  # tool list output schema refresh
```

**Structure Decision**: single core library + existing CLI/MCP front ends; no new module.

## Complexity Tracking

None.
