# Implementation Plan: Chart tools record the catalogue generator id in the edit trace

**Branch**: `feat/mg-3692-trace-generator` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

## Summary

The MG-3649 edit trace gains a generator object on generator directives and a `strategy@version` id on the occurrences
they produced. chart-morph fills it for the catalogue strategy it ran (`basis: "ran"`). chart-write and chart-replace
take an optional `generated` declaration (catalogue-checked) and give each declared span its own directive whose op is
the strategy id (`basis: "declared"`). Traces with no generator stay byte-identical. No reader changes: MG-3691's
op-based reader already counts such a directive as a generator.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang), CMake presets
**Primary Dependencies**: mg_core only (`mgl`, `generators` registry); no Qt, no network
**Storage**: none (traces are returned in tool results; callers keep them)
**Testing**: CTest: new `core.trace_generator` (Qt-free standalone check), existing `core.edit_trace`,
`cli.chart_edit_trace`, `cli.chart_replace`, MCP chart tool tests
**Target Platform**: Windows x64 (record), Linux, macOS (dev)
**Project Type**: library + CLI + MCP tool surface
**Performance Goals**: no measurable change (one catalogue digest per edit, computed once per process)
**Constraints**: traces with no generator byte-identical (FR-008); declared writes give the same chart and MIDI bytes
**Scale/Scope**: three tools, one trace format, ~300 lines of code and tests

## Constitution Check

- I Native toolchains: C++/CMake only; no new `_WIN32`. PASS
- II Local-first, deterministic core: Qt-free, offline; the digest and ids are deterministic. PASS
- III Modular engines: catalogue read through the existing registry. PASS
- IV Verified MIDI correctness: chart and MIDI bytes unchanged by a declaration, checked by test. PASS
- V Proportionate verification: one new standalone check plus targeted existing suites. PASS
- VI Honest quality, no unsupported claims: `basis` separates a declared span from a span the tool ran; the trace never
  claims a regeneration it did not do. PASS
- VII Provenance: adds provenance; no secrets, no copied music (synthetic fixture charts only). PASS

## Project Structure

### Documentation (this feature)

```text
specs/3692-mg-3692-chart-trace-generator-id/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/trace-generator.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/mgl/edit_trace.h      TraceRequest: per-directive generator object, after-note directive map
src/mgl/edit_trace.cpp                    copy generator onto directives; stamp occurrences of generator directives
src/mgl/chart_writer.cpp                  morph: generator for its strategy; write/replace: `generated` validation and spans
include/midigenesis/generators/catalog_metadata.h, src/generators/catalog_metadata.cpp
                                          catalogueSha256(registry) shared with the reproducibility manifest
src/export/package.cpp                    uses catalogueSha256 (same value, FR-009)
src/mcp/tools/mgl_tools.cpp               `generated` in the chart-write and chart-replace input schemas
docs/cli/README.md                        chart-write / chart-replace `generated`; trace generator fields
tests/core_standalone/trace_generator_check.cpp + tests/catalog/CMakeLists.txt  core.trace_generator
```

**Structure Decision**: all logic in mg_core (`mgl`), reusing the generator registry; surfaces only pass JSON through.

## Complexity Tracking

None.
