# Implementation Plan: MG-3637 · CHART v2 computed beside v1

**Branch**: `feat/mg-3637-chart-v2` | **Date**: 2026-12-17 | **Spec**: [spec.md](spec.md)

## Summary

Add an optional original (O) chart input to the chart analyze contract. With it, the core computes a frozen CHART v2
block (capped role, per-lane velocity against O bands, harmonic-overlap diagnostic, v2 composite and v1-v2 differences)
beside the unchanged v1 report. Without it the report is byte-identical to today's.

## Technical Context

**Language/Version**: C++20 (MSVC, CMake presets); mg_core stays Qt-free.
**Primary Dependencies**: existing mg_core analysis (`computeMetrics`, `compositeScore`, `weightProfileFor`,
`unpitchedSoundLane`), chart reader (`readChart`, `expandChart`, `toComposition`), `sha256Hex` (core/project.h).
**Storage**: N/A (read-only analysis).
**Testing**: CTest executable `chart_analysis_check` (tests/mgl), new case `v2`; CLI and MCP suites for the new input.
**Target Platform**: Windows x64 of record; Linux/macOS dev builds unaffected.
**Project Type**: library + CLI (`studio chart analyze`) + MCP tool (`chart.analyze`).
**Performance Goals**: O analysis at most doubles analyze time; harmonic overlap is a per-pair sweep, O(n log n).
**Constraints**: same input caps for O as for the candidate (262,144 bytes, 50,000 notes, 512 sections).
**Scale/Scope**: one title per call; the 200-title run is out of scope (FR-011).

## Constitution Check

- II Offline, deterministic core: v2 is pure computation in mg_core, no Qt, network or file access. PASS.
- IV Verified correctness: refusals for bad O input are tested. PASS.
- V Proportionate verification: focused tests (v1 golden, v2 cap, bands, sparse lane, definition hash). PASS.
- VI Honest quality: v2 is labelled a candidate beside official v1; the overlap is labelled diagnostic. PASS.
- VII Privacy: no private titles or private data enter fixtures; the 200 titles are not read. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/3637-mg-3637-chart-v2-beside-v1/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
├── contracts/chart-v2-definition.txt   # the frozen definition text (hashed)
├── contracts/analyze-contract.md       # the O input and the chart_v2 output block
└── checklists/
```

### Source Code (repository root)

```text
include/midigenesis/analysis/chart_analysis.h   # chartV2Definition(), chartV2DefinitionSha256()
src/analysis/chart_analysis.cpp                 # options["original"], chart_v2 block, schema
src/cli/studio/studio_chart.cpp                 # --original FILE (holdout refusal, size cap), catalog param
src/mcp/tools/mgl_tools.cpp                     # "original" input property
tests/mgl/chart_analysis_check.cpp              # case v2 (+ registration in tests/mgl/CMakeLists.txt)
tests/resources/generated/..., tests/fixtures/mcp/interop/tools.catalog.txt, census goldens  # regenerated
```

**Structure Decision**: extend the existing chart analysis module; no new library or target.

## Design notes

- The definition text in `contracts/chart-v2-definition.txt` is embedded verbatim as a core constant; its SHA-256
  (`8b6251709f7712c2b5b0f1b419d854a4df7d82fe63391768b85e2323adb88fa7`, LF bytes) is reported as `definition_sha256` and
  pinned by the test, so any definition change fails the test (frozen).
- O is read with the same `scratch` path as the candidate and the same lane-class step; its metrics are not needed,
  only lane medians, velocity bands and note intervals.
- Lanes are indexed by dialect lane position (chart tracks follow the dialect lane order), keyed in output by lane code.
- The v2 composite is `compositeScore` over a copy of the v1 metric vector with the two terms replaced (unknown when the
  v2 term is unknown), so other terms and v1's unknown rules are shared exactly.

## Complexity Tracking

None.
