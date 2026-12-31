# Implementation Plan: Damage that stops a check is named, and a stopped change can be put right

**Branch**: `feat/mg-4856-opening-is-safe` (MG-5015) | **Date**: 2026-12-26 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/5015-mg-5015-damage-that-stops-a-check/spec.md`; research RECHECK/MG-4909-b, finding S1.

## Summary

There are now two checks. The strict one stays for backup, restore and the check before a write. The telling one is for `health`, `validate` and the
studio; it goes on after damage and names it. A stopped change gets its own code where the store reports errors, so every reader says the same;
the studio takes it back with a short writing connection while it holds the lock.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang for Linux and macOS CI)

**Primary Dependencies**: mg_workspace_qt (the store), mg_ws_cli (the commands), the studio's document

**Storage**: the song file; no new format

**Testing**: CTest; two tests of the commands, one of the studio (offscreen), two core checks

**Target Platform**: Windows x64 (record), Linux and macOS (development CI)

**Project Type**: desktop application and command line program

**Performance Goals**: the telling check reads as much as the strict one

**Constraints**: no reading command writes; codes of the strict check unchanged; mg_core stays Qt-free

**Scale/Scope**: 5 source files, 1 guide, 6 test files

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| I Native toolchains | C++ and CMake only | pass |
| II Local-first, offline, deterministic core | no network | pass |
| III Safe optional integrations | not touched | pass |
| IV Verified MIDI correctness | the scores of all versions are compared after a stopped change | pass |
| V Proportionate verification | five tests, six plants | pass |
| VI Honest quality | the spec says that a real stop of the product wasn't tried | pass |
| VII Provenance and privacy | not touched | pass |
| Studio 2.0 | the file is changed only under the song's lock; damaged songs stay as they are | pass |

Post-design re-check: unchanged, pass.

## Design by FR

| FR | Where | Change |
|---|---|---|
| FR-001 | `src/workspace_qt/sqlite_store.cpp`, `include/midigenesis/workspace_qt/sqlite_store.h` | the telling check `songProblems()` |
| FR-001 | `src/cli_ws/ws_cli.cpp`, `src/gui/document.cpp` | `health`, `validate` and the studio use it |
| FR-002 | `src/workspace_qt/sqlite_store.cpp` | the strict check `integrityProblems()` stays as it was |
| FR-003, FR-005 | `src/workspace_qt/sqlite_store.cpp`, `src/cli_ws/ws_cli.cpp`, `src/cli/studio/studio_core.cpp` | the code `ws.open.stopped_change` with exit code 7; the look before an upgrade lets a writing open go on |
| FR-004 | `src/gui/document.cpp`, `src/workspace_qt/sqlite_store.cpp` | the studio calls `takeBackStoppedChange()` under the lock and checks again |
| FR-006 | `docs/cli/README.md` | both answers |

## Project Structure

### Documentation (this feature)

```text
specs/5015-mg-5015-damage-that-stops-a-check/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/song-check.md
└── checklists/
```

### Source Code (repository root)

```text
include/midigenesis/workspace_qt/sqlite_store.h
src/workspace_qt/sqlite_store.cpp
src/cli_ws/ws_cli.cpp
src/cli/studio/studio_core.cpp
src/gui/document.cpp
tests/cli/ws_provider/test_mg4909_older_format.cpp
tests/core_standalone/workspace_backup_check.cpp
tests/core_standalone/workspace_restore_check.cpp
tests/gui/test_mg4049_damaged_song_guard.cpp
```

**Structure Decision**: a second check beside the strict one, not a switch in it: whoever guards a write can't get the softer answer by mistake.

## Complexity Tracking

No violation.
