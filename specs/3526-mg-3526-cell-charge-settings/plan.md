# Implementation Plan: Result cells store the billed charge and the settings

**Branch**: `feat/mg-3526-3528` | **Date**: 2026-12-18 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/3526-mg-3526-cell-charge-settings/spec.md`

## Summary

The factory runner adds a `bench` part (`mg.bench_cell/1`) to every attempt record: state, charge, estimate, settings and
reached_model. A Qt-free reader lists every planned cell of a run (not_run when there is no attempt, old when the record
has no bench part) and checks a JSONL export (refusing incomplete lines and a cut last line). New CLI verb
`factory cells`. Nothing else in the record, the pin, consent, caps or sends changes.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: none new (mg_core Json, platform file helpers)

**Storage**: attempt records `RUN/cells/NNN/attempt-K/record.json` (added field); JSONL export on stdout

**Testing**: new `core.factory_cells` (tests/core_standalone/factory_cells_check.cpp) over the planted mock route;
`core.factory_run` must stay green unchanged

**Target Platform**: Windows x64 (record), Linux, macOS

**Project Type**: CLI over the Qt-free core

**Performance Goals**: n/a

**Constraints**: Qt-free core; no record text (request, reply, system) in the cells output; pin and plan sha unchanged

**Scale/Scope**: up to 9999 cells per run

## Constitution Check

- II Local-first, deterministic: the reader is offline and deterministic (cell order). Pass.
- III Safe integrations: no send, cap, consent or retry change. Pass.
- V Proportionate verification: one check program with planted runs and planted files. Pass.
- VI Honest quality: the billed charge is null with a source when the route does not bill; never guessed. Pass.
- VII Provenance and privacy: settings and binary sha recorded; no model text printed. Pass.

## Project Structure

```text
specs/3526-mg-3526-cell-charge-settings/  plan.md research.md data-model.md quickstart.md contracts/factory-cells.md
                                          checklists/ tasks.md
include/midigenesis/ai/factory.h          kBenchCellSchema, benchPart, readRunCells, checkBenchCellsJsonl
src/ai/factory/factory_run.cpp            bench part at both record writes
src/ai/factory/factory_cells.cpp          state mapping, readers (new)
src/cli/factory_batch_cli.cpp             `factory cells --run DIR | --check FILE`
tests/core_standalone/factory_cells_check.cpp, tests/core/CMakeLists.txt   core.factory_cells
docs/cli/README.md                        factory usage line
```

**Structure Decision**: extend the factory module (MG-3656); one new source file for the readers.

## Complexity Tracking

None.
