# Implementation Plan: File and function size report, no quota

**Branch**: `round8/specs` (spec folder `specs/1167-mg-1167-file-and-function-size-report-no-quota`) | **Date**: 2026-12-10 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1167-mg-1167-file-and-function-size-report-no-quota/spec.md`

## Summary

Add `mg_repo_check size-report` that walks the tracked C++ and CMake files of the four areas, counts physical and code
lines, finds functions with a plain brace scanner (C++) and `function()/endfunction()` / `macro()/endmacro()` pairs
(CMake), and writes a deterministic Markdown report (totals, 20 longest files, 20 longest functions, excluded and
pinned paths, scanner limits, change since the committed copy). `governance.size_report` runs it and passes whenever the
report is written. A `--write` form refreshes `docs/lab/engineering/reports/size-report.md`. No quota anywhere.

## Technical Context

**Language/Version**: C++20 in `mg_repo_check` (standard library, no regex)

**Primary Dependencies**: MG-1006 classification and exclusion rules; MG-1029/1030 read the report

**Storage**: report in the build folder (`<build>/reports/size-report.md`); committed copy `docs/lab/engineering/reports/size-report.md`; fixtures `tests/governance/size_report/fixtures/`

**Testing**: `governance.size_report` (real tree), `governance.size_report_fixtures` (planted trees with expected reports)

**Target Platform**: Windows x64 of record; Linux and macOS CI

**Project Type**: report tool

**Performance Goals**: under 30 s over about 3,000 files

**Constraints**: deterministic bytes (no date or time in the body; the commit comes from an option); no threshold wording; pinned files only marked

**Scale/Scope**: src/, include/, tools/, tests/ C++ and all CMake files

## Constitution Check

| Principle | Status | Note |
|---|---|---|
| I Native toolchains | PASS | C++ subcommand |
| II Deterministic | PASS | sorted output, no clock |
| V Test-first evidence | PASS | planted fixtures with expected report text |

## Project Structure

```text
specs/1167-mg-1167-file-and-function-size-report-no-quota/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/size-report.md
└── tasks.md

tools/repo_check/checks/size_report.cpp
tests/governance/size_report/{fixtures/, size_report.cmake}
docs/lab/engineering/reports/size-report.md (committed copy, written by --write)
```

## Phase outputs

[research.md](research.md), [data-model.md](data-model.md), [contracts/size-report.md](contracts/size-report.md), [quickstart.md](quickstart.md)

## Post-design Constitution Check

Unchanged, all PASS.

## Complexity Tracking

None.
