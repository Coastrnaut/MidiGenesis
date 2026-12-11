# Implementation Plan: Evidence backend check (MG-1222)

**Branch**: `feat/mg-1220-1224-cli-lanes` | **Date**: 2026-12-11 | **Spec**: [spec.md](spec.md)

## Summary

`mg_evidence backend-check --cells CELLS.jsonl --analysis PLAN.json [--out REPORT.json]` in
`tools/evidence/cli_backend_check.cpp`. It validates the cells with MG-1221's `clibackend::validateCellRecords`
(refusal passes through unchanged), parses the plan (`mg.evidence.analysis_units/1`, exit 7 `backend_check.plan` when
malformed), applies the five pooling rules over every unit in plan order, writes the canonical report and exits 0 or 5.

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_evidence_lib (cli.h, canonjson, files), cli_backend.h |
**Storage**: two input files, optional report | **Testing**: `tests/evidence/cli_backend/check.cmake`
(`evidence.r8_cli_backend_check`) | **Target Platform**: Windows, Linux, macOS | **Constraints**: Qt-free, no process,
no network, no env reads | **Scale/Scope**: about 200 lines

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchains | Pass: C++/CMake |
| II Offline, deterministic | Pass: canonical report, no network |
| V Test-first | Pass: one planted plan per rule plus the split and switched plans |
| VI Honest quality | Pass: mock fixtures; `mock_cells` reported |
| VII Privacy | Pass: no credential or env read |

Post-design re-check: pass.

## Project Structure

```text
tools/evidence/cli_backend_check.cpp          # backend-check command
tools/evidence/cli_backend.h                  # declares backendCheckCommand()
tools/evidence/cli_backend.cpp                # cliBackendCommands() adds it
tools/evidence/CMakeLists.txt                 # one source line
tests/evidence/cli_backend/check.cmake        # test script
tests/evidence/cli_backend/fixtures/plans/*   # synthetic cells and plans
```

## Complexity Tracking

None.
