# Implementation Plan: Opening never creates a song

**Branch**: `feat/mg-4856-opening-is-safe` (MG-4856) | **Date**: 2026-12-26 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4856-mg-4856-opening-never-creates/spec.md`; ruling 298; research SWEEP-Z, Z-1.

## Summary

One function answers "does this folder hold a finished song?" without writing anything. The studio gets two ways to a song instead of one: open,
which asks that function first and never creates, and create, which only New Song uses. The commands and the tool server ask the same function.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang for Linux and macOS CI)

**Primary Dependencies**: mg_workspace_qt (the song file and its lock), the studio, the command line programs

**Storage**: the song folder, only read; a small scratch copy in the temporary folder when a journal is present

**Testing**: CTest; offscreen window tests, the real command line programs and the real studio program

**Target Platform**: Windows x64 (record), Linux and macOS (development CI)

**Project Type**: desktop studio and command line programs over a Qt-free core library

**Performance Goals**: no measurable wait for a local song; the window goes on painting while a file that is only online is fetched

**Constraints**: nothing is written into the folder; a finished song is never refused

**Scale/Scope**: 13 source and header files, 1 guide, 3 new test files, 3 changed ones

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| I Native toolchains | C++ and CMake only | pass |
| II Local-first, offline, deterministic core | no network; mg_core untouched | pass |
| III Safe optional integrations | the tool server no longer creates songs | pass |
| IV Verified MIDI correctness | the arrived song opens with its notes | pass |
| V Proportionate verification | tests through the window, the commands and the real program; six plants | pass |
| VI Honest quality | no real synchronised folder was tried, and the spec says so | pass |
| VII Provenance and privacy | the scratch copy stays on the computer and is removed | pass |
| Studio 2.0 | one shared way to open (MG-4049) stays one | pass |

Post-design re-check: unchanged, pass.

## Design by FR

| FR | Where | Change |
|---|---|---|
| FR-001 to FR-003, FR-005 | `src/workspace_qt/project_lock.cpp`, `src/workspace_qt/sqlite_store.cpp` and their headers | the question, its three refusals, and an open that asks it first |
| FR-001, FR-006 | `src/gui/document.cpp`, `src/gui/document.h` | open and create are two ways; the question runs beside the window's thread, before the question about unsaved changes, and once more under the lock |
| FR-001 | `src/gui/mainwindow.cpp`, `src/gui/mainwindow.h`, `src/gui/main.cpp`, `src/gui/ai_new_song_window.cpp` | the start screen, `--workspace` and a stored AI song use the open |
| FR-001 | `src/cli_ws/ws_cli.cpp`, `src/cli_ws/studio_host.cpp`, `src/cli_ws/mcp_main.cpp` | commands and the tool server ask the question before they open for writing |
| FR-004 | the same files | New Song, `create` and the imports keep their way |
| FR-007 | `docs/guides/quickstart.md` | one sentence |

## Project Structure

### Documentation (this feature)

```text
specs/4856-mg-4856-opening-never-creates/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/ways-to-a-song.md
└── checklists/
```

### Source Code (repository root)

```text
src/workspace_qt/project_lock.cpp  sqlite_store.cpp
src/gui/document.cpp  mainwindow.cpp  main.cpp  ai_new_song_window.cpp
src/cli_ws/ws_cli.cpp  studio_host.cpp  mcp_main.cpp
tests/gui/test_mg4856_opening_is_safe.cpp
tests/cli/mg4856_opening_is_safe.cmake
tests/qt/studio_opening_is_safe.cmake
tests/gui/test_mg4049_damaged_song_guard.cpp  test_mg4350_recovery_every_door.cpp  test_start_screen.cpp  test_enter_key.cpp (changed)
```

**Structure Decision**: the rule stands beside the song's lock, which every program that opens a song already uses.

## Complexity Tracking

No violation.
