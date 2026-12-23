# Implementation Plan: Answers after a safety stop are their own group in comparisons of arms

**Branch**: `feat/mg-4164-safety-retries-group` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4164-mg-4164-comparisons-separate-safety-retries/spec.md`

## Summary

The cells export of a run gets a `group` field on the lines of answers after a safety stop (and of old answers whose stream
cannot be read); the cells check counts both groups, gives the figures without them and, with `--json`, lists the cell numbers;
the evidence tool's cell record takes an optional `safety_stop_group` mark and the backend check refuses a unit that pools the
group with normal cells unless the unit says so. Every output without a group keeps its bytes.

## Technical Context

**Language/Version**: C++20 (MSVC on Windows of record; GCC/Clang and Apple Clang build the same code)

**Primary Dependencies**: mg_core only (factory cells reader, MG-4119 stream reader `streamFacts`, Json); mg_evidence for the
backend check. No Qt.

**Storage**: read-only run folders (`run.json`, attempt `record.json`, `acceptance.json`, `stream.jsonl`)

**Testing**: CTest `core.factory_cells` (planted run folders, Qt-free), `cli.factory_cells` (the command over planted files),
`evidence.cli_backend_fields` and `evidence.cli_backend_check` (planted cell records and plans), plus the byte checks of
today's fixtures inside those tests

**Target Platform**: Windows x64 of record; Linux and macOS build the same code

**Project Type**: CLI tools over a Qt-free core

**Performance Goals**: one stream read (at most 64 MiB) per Claude Code answer without a mark; nothing else new

**Constraints**: mg_core stays Qt-free; no program start, no provider, no credential read; outputs without a group are byte for
byte today's (AC-2); no frozen analysis or registered entry changes (AC-4)

**Scale/Scope**: runs of up to a few hundred cells

## Constitution Check

- I Platforms: no platform seam; no `_WIN32` code added. Pass.
- II Qt-free core: all factory changes are in src/ai/factory (mg_core); the evidence change is in tools/evidence. Pass.
- Offline default: nothing is sent; tests use planted folders and fixtures only. Pass.
- Evidence and frozen records: no frozen analysis method changes; the new marks are optional and absent from every existing
  fixture, so existing reports keep their bytes. Pass.
- Spec Kit and tests: one spec folder, targeted tests on the touched areas. Pass.

Re-check after design: unchanged, pass.

## Project Structure

### Documentation (this feature)

```text
specs/4164-mg-4164-comparisons-separate-safety-retries/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/factory-cells-groups.md, contracts/backend-check-groups.md
└── checklists/
```

### Source Code (repository root)

```text
include/midigenesis/ai/factory.h         # safetyGroupOf() declaration; checkBenchCellsJsonl gains the cell-list switch
src/ai/factory/factory_cells.cpp         # group of a cell (record, bench, accepted retry, stream), export field, check counts
src/cli/factory_batch_cli.cpp            # cells --check passes --json; usage line
tools/evidence/cli_backend.h/.cpp        # CellRecord.safetyStopGroup, value check
tools/evidence/cli_backend_check.cpp     # unit declaration, safety_pooled rule, per-unit groups in the report
tests/core_standalone/factory_cells_check.cpp     # planted groups, old records, byte checks
tests/cli/factory_cells.cmake                     # --check with groups, --json lists, unchanged bytes
tests/evidence/cli_backend/check.cmake, fields.cmake, fixtures/   # group fixtures and plans
specs/3526-.../contracts (unchanged), docs/cli/README.md (factory cells section)
```

**Structure Decision**: the existing reader, command and checks; no new library, target or test program.

## Complexity Tracking

None.
