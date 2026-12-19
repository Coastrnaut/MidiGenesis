# Implementation Plan: A time stop keeps the finished work and lists the rest

**Branch**: `feat/g007-workspace` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/1631-mg-1631-song-workspace-musician-persist-part-1-of-2-part-2/spec.md`

## Summary

`runFullSongWorkflow` starts its shared budget at the start of the compose and checks the budget's time before each
window (part) starts, for offline and provider windows alike; a window that starts after the limit is refused with the
existing `orch.parallel.budget_time` code, so it ends as `budget_exhausted` and writes nothing, while every merged window
stays on the stage drafts. After the stages, when the limit was reached, the report gets a `TimeStop` record (message,
complete sections, last complete section, remaining windows) and the review stage is skipped. `midigenesis_ws compose`
gains `--time-limit SECONDS`, prints the message and the remaining parts on separate lines, adds `time_stop` to its JSON
and exits 9 (budget). A test clock seam makes the stop deterministic.

## Technical Context

**Language/Version**: C++20 (Qt-free mg_core for the workflow; the CLI links the workspace adapters)
**Primary Dependencies**: `SharedBudget` (parallel_roles.h, clock seam exists), `runParallelBatch`, `FullSongReport`
**Storage**: unchanged; only draft branches are written, as today
**Testing**: new core check `tests/core_standalone/time_stop_check.cpp` registered as
`backlog.cap_0228.ac02_time_stop_keeps_last_section`; existing `core.full_song_standalone`, `core.compose_route*` and the
ws CLI tests
**Target Platform**: Windows x64 of record; Linux and macOS the same code
**Project Type**: desktop application with Qt-free core and command-line tools
**Performance Goals**: one mutex-guarded clock read per window
**Constraints**: core Qt-free; byte-identical results without a limit (FR-007); MCP tool schema unchanged
**Scale/Scope**: 2 core files, 1 CLI file, 1 new check

## Constitution Check

*GATE: passed before research and again after design.*

- Qt-free, offline, deterministic core: yes; the clock seam is for tests, the default is the steady clock.
- Human control: main is never written; the drafts are proposals as today.
- No silent stop: the stop is reported with its reason and the remaining work (Studio 2.0 "no invented progress").
- Proportionate verification: one core check with a planted stop, plus the CLI usage refusal.

No violation to justify.

## Project Structure

### Documentation (this feature)

```text
specs/1631-mg-1631-song-workspace-musician-persist-part-1-of-2-part-2/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/time-stop.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/orchestration/parallel_roles.h    SharedBudget::timeUp()
src/orchestration/parallel_roles.cpp                  timeUp()
include/midigenesis/orchestration/full_song_workflow.h FullSongOptions::clock (test seam), TimeStop, FullSongReport::timeStop
src/orchestration/full_song_workflow.cpp              budget at start, check per window, record, review skipped, JSON
src/cli_ws/ws_cli.cpp                                 compose --time-limit, text, JSON, exit 9
tests/core_standalone/time_stop_check.cpp             new check
tests/workspace/CMakeLists.txt                        registers it
```

**Structure Decision**: the record lives in the workflow report next to the critique stop, so every caller gets it.

## Complexity Tracking

None.
