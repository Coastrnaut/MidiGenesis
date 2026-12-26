# Implementation Plan: A damaged song of an older format is not upgraded by a command

**Branch**: `feat/mg-4909-older-format-not-damaged` (MG-4961) | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4961-mg-4961-damaged-older-not-upgraded/spec.md`; research J4909, S1.

## Summary

The one place through which every command opens a song for writing asks for the whole check of an older song before the upgrade. The check is
the one of MG-4909. `export` reads an older song through the scratch copy that the studio's dry run already makes.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang for Linux and macOS CI)

**Primary Dependencies**: mg_workspace_qt (the song file), the command line program

**Storage**: the song file; a scratch copy in the temporary folder during an export

**Testing**: CTest; the command line is run in process on real files

**Target Platform**: Windows x64 (record), Linux and macOS (development CI)

**Project Type**: desktop studio and command line program over a Qt-free core library

**Performance Goals**: about 0.01 s for each megabyte of the song, once at its upgrade (measured, see spec.md); at most 15 s for 1 GB

**Constraints**: nothing is written into a damaged song; the dry run's texts stay as they are

**Scale/Scope**: 4 source files, 2 headers, 1 test, 2 guides

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| I Native toolchains | C++ and CMake only | pass |
| II Local-first, offline, deterministic core | no network; mg_core untouched | pass |
| III Safe optional integrations | the tool server refuses in the same way | pass |
| IV Verified MIDI correctness | the exported score's fingerprint is compared with the healthy song's | pass |
| V Proportionate verification | five tests on real files, seven plants | pass |
| VI Honest quality | the cost is measured, and what was not measured is named | pass |
| VII Provenance and privacy | the scratch copy stays on the computer and is removed | pass |
| Studio 2.0 | no write into a damaged song | pass |

Post-design re-check: unchanged, pass.

## Design by FR

| FR | Where | Change |
|---|---|---|
| FR-001, FR-002 | `src/workspace_qt/project_lock.cpp`, `include/midigenesis/workspace_qt/sqlite_store.h` | both writable opens ask for the check |
| FR-001 to FR-003 | `src/workspace_qt/sqlite_store.cpp` | a read-only connection compares the steps and runs the check before the song is opened for writing; the check on the writing connection stays for a song that only a writing open can read; the refusal's text |
| FR-004, FR-005 | `src/cli_ws/studio_host.cpp`, `src/cli_ws/studio_host.h` | the dry run's scratch copy becomes a function that the export uses too; its upgrade makes no safety copy |
| FR-004, FR-005 | `src/cli_ws/ws_cli.cpp` (export) | an older song is read from that copy |
| FR-006 | `docs/cli/README.md`; also the restore procedure of `docs/architecture/README.md` | the refusal and the export |

The studio makes the same check before its own open (MG-4947), so its open doesn't ask for it a second time.

## Project Structure

### Documentation (this feature)

```text
specs/4961-mg-4961-damaged-older-not-upgraded/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/refusal-and-export.md
└── checklists/
```

### Source Code (repository root)

```text
include/midigenesis/workspace_qt/sqlite_store.h
src/workspace_qt/sqlite_store.cpp
src/workspace_qt/project_lock.cpp
src/cli_ws/studio_host.cpp
src/cli_ws/studio_host.h
src/cli_ws/ws_cli.cpp
tests/cli/ws_provider/test_mg4909_older_format.cpp
```

**Structure Decision**: the check stands in the song file's open and is asked for by the one function that all writing commands use.

## Complexity Tracking

No violation.
