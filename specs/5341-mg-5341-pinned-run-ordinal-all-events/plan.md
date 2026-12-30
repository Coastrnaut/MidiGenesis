# Implementation Plan: A repeated pinned run gets new ids however long the history is

**Branch**: `feat/g17-audit-faults-2` | **Date**: 2026-12-29 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/5341-mg-5341-pinned-run-ordinal-all-events/spec.md`

## Summary

`pinnedRunOrdinal` asks the store for all events instead of the last 1,000,000. One line changes. The test uses a stand-in for a very
long history, so no million events are made.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Apple Clang)

**Primary Dependencies**: none new

**Storage**: only read; no schema change

**Testing**: CTest `core.ws_event_ids_per_run` (`ws_event_ids_per_run_check` in `mg_core_tests`)

**Target Platform**: Windows x64 (of record), Linux x64, macOS arm64

**Project Type**: C++ library with a command line

**Performance Goals**: none new. Above 1,000,000 events a pinned run reads the rest of the events once

**Constraints**: `mg_core` stays Qt-free; ids of smaller songs stay byte for byte

**Scale/Scope**: one function, one test, one shared test header

## Constitution Check

| Principle | Check |
|---|---|
| I Native toolchains | No platform code. |
| II Offline, deterministic core | The ids still depend only on seed, clock and the stored events. |
| III Safe optional integrations | No provider, no network, no spend. |
| IV Verified MIDI | No music is touched. |
| V Honest verification | Test first; it is red on the test commit. |
| VI No unsupported claims | None made. |
| VII Privacy and licence | Nothing new is stored or shown. |

No violation, before and after the design.

## Design by FR

- **FR-001, FR-002**: `src/workspace/store.cpp`, `pinnedRunOrdinal`: the limit becomes the largest 32-bit number, as in `songLabel`
  (`src/workspace/song_origin.cpp`). Both stores take it: SQLite as `LIMIT`, the memory store as an upper bound.
- **FR-003**: unchanged code; the error of the reader is passed on.
- The comment in `include/midigenesis/workspace/store.h` says that all events count.

## Project Structure

```text
specs/5341-mg-5341-pinned-run-ordinal-all-events/
├── spec.md, plan.md, research.md, data-model.md, quickstart.md, tasks.md
└── checklists/requirements.md, checklists/count.md

src/workspace/store.cpp                                pinnedRunOrdinal
include/midigenesis/workspace/store.h                  its comment
tests/core_standalone/pass_through_reader.h            a reader that passes every question on (moved from damage_context_check.cpp)
tests/core_standalone/damage_context_check.cpp         uses it
tests/core_standalone/ws_event_ids_per_run_check.cpp   the long history
```

**Structure Decision**: an existing test is extended, so no registration changes. No contract file: no command, message or format changes.

## Notes

`mg_ledger bind` was not run: this branch may not build, so there is no `mg_ledger`. The ledger entry already names this folder.

## Complexity Tracking

None.
