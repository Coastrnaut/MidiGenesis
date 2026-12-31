# Implementation Plan: The song library finds a song of an older format where it lies

**Branch**: `feat/mg-4909-older-format-not-damaged` (MG-4946) | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4946-mg-4946-library-finds-older-song/spec.md`

## Summary

When the normal reading open refuses a song because of its older format, the library opens it as it is, the way MG-4909's check does, and
reads the few facts it needs with one query. All three library commands use the same function.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang for Linux and macOS CI)

**Primary Dependencies**: mg_workspace_qt (the song file), the command line program

**Storage**: the song file, read only; the library's own index file as today

**Testing**: CTest; the command line is run in process on real files

**Target Platform**: Windows x64 (record), Linux and macOS (development CI)

**Project Type**: desktop studio and command line program over a Qt-free core library

**Performance Goals**: one open and one query more for each older song; songs of the current format as before

**Constraints**: nothing is written into the song folder

**Scale/Scope**: 2 source files, 1 test, 1 guide

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| I Native toolchains | C++ and CMake only | pass |
| II Local-first, offline, deterministic core | no network; mg_core untouched | pass |
| III Safe optional integrations | none touched | pass |
| IV Verified MIDI correctness | no music is read or written | pass |
| V Proportionate verification | one test on real files, two plants | pass |
| VI Honest quality | a healthy song is no longer called unreadable or missing | pass |
| VII Provenance and privacy | no data leaves the computer | pass |
| Studio 2.0 | reading never changes a song | pass |

Post-design re-check: unchanged, pass.

## Design by FR

| FR | Where | Change |
|---|---|---|
| FR-001, FR-003 | `src/workspace_qt/sqlite_store.cpp`, `include/midigenesis/workspace_qt/sqlite_store.h` | olderSong(): the facts of an older song in one query |
| FR-001 | `src/cli_ws/ws_cli.cpp` (sightSong) | tries the normal open, then the open as it is; once more when the song was upgraded meanwhile |
| FR-002 | `src/cli_ws/ws_cli.cpp` (resolve) | the identity at the remembered place comes from the same function |
| FR-004 | `docs/cli/README.md` | one line in the section on the song library |

## Project Structure

### Documentation (this feature)

```text
specs/4946-mg-4946-library-finds-older-song/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/library-answers.md
└── checklists/
```

### Source Code (repository root)

```text
include/midigenesis/workspace_qt/sqlite_store.h
src/workspace_qt/sqlite_store.cpp
src/cli_ws/ws_cli.cpp
tests/cli/ws_provider/test_mg4909_older_format.cpp
```

**Structure Decision**: the query stands with the song file's other checks of an older format; the library core needs no change.

## Complexity Tracking

No violation.
