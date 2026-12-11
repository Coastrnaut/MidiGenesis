# Implementation Plan: Evidence backend field (MG-1221)

**Branch**: `feat/mg-1220-1224-cli-lanes` | **Date**: 2026-12-11 | **Spec**: [spec.md](spec.md)

## Summary

A Qt-free validator for the cell record contract `mg.evidence.cell_backend/1` in `tools/evidence/cli_backend.{h,cpp}`
(`validateCellRecords(text) -> CellSet` throwing `EvidenceError` with `backend_fields.<detail>`), and one command
`mg_evidence backend-fields --in FILE [--out FILE]` that prints the per-backend counts and writes the canonical report.
MG-1222 reuses the same validator. Tests are cmake -P scripts over synthetic fixtures (`mock: true`).

## Technical Context

**Language/Version**: C++20 | **Primary Dependencies**: mg_core JSON reader, mg_evidence_lib (cli.h envelope,
canonjson) | **Storage**: input file read once; optional report file | **Testing**: `tests/evidence/cli_backend/fields.cmake`
(CTest `evidence.r8_cli_backend_fields`) | **Target Platform**: Windows, Linux, macOS | **Constraints**: Qt-free, no
process start, no network, no environment reads, exit table of cli.h (0, 2, 3, 7) | **Scale/Scope**: about 250 lines

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchains | Pass: C++20 + CMake, no new Python |
| II Offline, deterministic core | Pass: no network, no process, canonical report bytes |
| V Test-first, evidence | Pass: planted fixtures per refusal code; the ctest names the feature |
| VI Honest quality | Pass: fixtures are synthetic and `mock: true`; no real CLI cell exists |
| VII Privacy | Pass: never reads credentials or env; secret-like field names refused without printing values (Q6) |

Re-check after design: unchanged, pass.

## Project Structure

```text
tools/evidence/cli_backend.h/.cpp            # contract constants, validator, backend-fields command (+ MG-1222 check)
tools/evidence/commands.h, commands.cpp      # one factory line each
tools/evidence/CMakeLists.txt                # one source line
tests/evidence/cli_backend/cli_backend.cmake # registration (included at the end of tests/evidence/CMakeLists.txt)
tests/evidence/cli_backend/fields.cmake      # the test script
tests/evidence/cli_backend/fixtures/*.jsonl  # synthetic cells
```

## Complexity Tracking

None.
