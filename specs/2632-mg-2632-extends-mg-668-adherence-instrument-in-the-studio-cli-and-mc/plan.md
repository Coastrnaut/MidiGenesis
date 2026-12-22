# Implementation Plan: MG-2632 Omitted-target baseline for adherence attainment

**Branch**: `feat/r7-g095-studio-cli` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2632-mg-2632-extends-mg-668-adherence-instrument-in-the-studio-cli-and-mc/spec.md`

## Summary

One Qt-free function, `analysis::adherenceBaselineJson(const Json& instrumentReport)`, reads an MG-668 instrument
report and returns the `baseline` part: the default table, one entry per given tempo, metre and key field of
`plan_vs_brief` and `score_vs_plan`, and the attainment summary. `studio adherence --baseline` and MCP
`evaluate.adherence` with `baseline: true` attach it to the report; without the flag nothing changes. AC-1 and AC-8 are
proved by MG-668's named tests. The rest of the id is a proposed split (spec).

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core analysis (brief_adherence.h), mg_studio_cli (studio_adherence.cpp), mg_mcp (evaluation_tools.cpp)

**Storage**: N/A

**Testing**: CTest; new Qt-free check program `adherence_baseline_check` (mg_core_tests) registered as `backlog.r8_359.ac02`; existing `cli.r6_studio_adherence`, `mcp.r6_evaluate_adherence`, `core.r6_adherence_planted` unchanged

**Target Platform**: Windows x64 (record), Linux x64, macOS arm64

**Project Type**: CLI + MCP tool

**Performance Goals**: N/A (a pass over a small JSON report)

**Constraints**: Qt-free; byte identity without the flag; evidence goldens unchanged

**Scale/Scope**: one function, two call sites, two schemas, one test program

## Constitution Check

- II Deterministic, offline core: computed from the report alone (pass).
- V/VI Honest measurement: defaults are named and passes on defaults are separated, never hidden; verdicts unchanged (pass).
- MCP tool budget: no new tool; one optional input on `evaluate.adherence` (pass).
- Qt-free: the function lives in mg_core analysis (pass).

## Project Structure

### Documentation (this feature)

```text
specs/2632-mg-2632-extends-mg-668-adherence-instrument-in-the-studio-cli-and-mc/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md
├── contracts/baseline.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/analysis/brief_adherence.h   # declaration + default table constants
src/analysis/adherence/adherence_baseline.cpp    # new: adherenceBaselineJson
src/cli/studio/studio_adherence.cpp              # --baseline param, catalog params/output/example
src/mcp/tools/evaluation_tools.cpp               # baseline input, instrument.baseline output schema (small shared change)
tests/core_standalone/adherence_baseline_check.cpp  # new check (CLI route through st::run, MCP route through the tool)
tests/cli/CMakeLists.txt                          # registers backlog.r8_359.ac02
tests/resources/generated/reference/cli/*.md      # regenerated catalogs
docs/cli/README.md                                # one paragraph
```

**Structure Decision**: the function reads the report JSON, so the instrument builder is untouched (MG-668 goldens stay identical).

## Complexity Tracking

None.
