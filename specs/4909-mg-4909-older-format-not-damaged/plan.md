# Implementation Plan: A healthy song of an older format is not called damaged

**Branch**: `feat/mg-4909-older-format-not-damaged` (MG-4909) | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4909-mg-4909-older-format-not-damaged/spec.md`; research R291, finding F2.

## Summary

When the reading open of `health` or `validate` fails because the file needs an upgrade, the command opens the file a second
time for an integrity check only (the open that MG-4049 made for the studio) and checks what needs no upgrade. No finding: exit 0
with the older-format text. A finding: named damage, exit 5. `health` refuses a newer format as `validate` does.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang for Linux and macOS CI)

**Primary Dependencies**: mg_core (Qt-free: health report, wording), mg_workspace_qt (the song file), mg_ws_cli (the commands)

**Storage**: the song file, read only; nothing is stored

**Testing**: CTest. `tests/cli/ws_provider/test_mg4909_older_format.cpp` runs the commands in process on real files;
`tests/core_standalone/workspace_health_check.cpp` covers the report.

**Target Platform**: Windows x64 (record), Linux and macOS (development CI)

**Project Type**: command line program over a Qt-free core library

**Performance Goals**: an older song costs one more open and one pass over the file, as a current song costs today; other songs
cost nothing more

**Constraints**: no upgrade, no write, no change of any answer for songs of the current format; mg_core stays Qt-free

**Scale/Scope**: 4 source files with their headers, 2 test files, 2 guides

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| I Native toolchains | C++ and CMake only | pass |
| II Local-first, offline, deterministic core | no network; wording and report are pure functions in mg_core | pass |
| III Safe optional integrations | none touched | pass |
| IV Verified MIDI correctness | no music is read or written | pass |
| V Proportionate verification | each scenario has a test, eleven plants | pass |
| VI Honest quality | the answer names what was not checked | pass |
| VII Provenance and privacy | no new data leaves the song folder | pass |
| Studio 2.0 | the song is never changed by a check | pass |

Post-design re-check: unchanged, pass.

## Design by FR

| FR | Where | Change |
|---|---|---|
| FR-001 | `src/cli_ws/ws_cli.cpp` (openForCheck, cmdHealth, cmdValidate), `src/workspace/health.cpp` | a failed reading open with `ws.store.read_only` is checked as an older format; the issue `ws.health.older_format` keeps saving allowed |
| FR-002 | `src/workspace/migration_safety.cpp` (olderFormatText, olderFormatChecked, olderFormatJson) | one wording and one JSON object for both commands |
| FR-003 | `src/cli_ws/ws_cli.cpp` | the second open is read-only and for the integrity check only |
| FR-004 | `src/workspace_qt/sqlite_store.cpp` (olderFormat) | pages, links and stored objects as in fileProblems, plus the record checks whose columns exist, the song record and the recorded steps, in one read transaction |
| FR-005 | `src/cli_ws/ws_cli.cpp` (cmdHealth) | `ws.schema.newer` is refused |
| FR-007 | `src/cli_ws/ws_cli.cpp` (openForCheck, couldNotCheck), `src/workspace_qt/sqlite_store.cpp` (open, olderFormat) | one repeat; busy, I/O and permission faults are no finding; the unchangeable retry returns its own answer |
| FR-004 | `src/workspace_qt/sqlite_store.cpp` (addCheckLines, stoppedByDamage) | a check that damage stops becomes a finding beside the earlier ones |
| FR-007 | `src/gui/document.cpp`, `src/gui/document.h` (checkSongFile), `songCouldNotBeRead` | the studio refuses a busy or unreadable song with its reason |
| FR-008 | `src/workspace/health.cpp` (corruptIssue), `src/cli_ws/ws_cli.cpp` | only a restore for a damaged older song |
| FR-006 | `docs/cli/README.md`, `docs/architecture/README.md` | the third answer |

## Project Structure

### Documentation (this feature)

```text
specs/4909-mg-4909-older-format-not-damaged/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/older-format.md
└── checklists/
```

### Source Code (repository root)

```text
include/midigenesis/workspace/          health.h, migration_safety.h
include/midigenesis/workspace_qt/       sqlite_store.h
src/workspace/                          health.cpp, migration_safety.cpp
src/workspace_qt/sqlite_store.cpp
src/cli_ws/ws_cli.cpp
tests/support/                          protected_folder.h
tests/cli/ws_provider/                  test_mg4909_older_format.cpp
tests/core_standalone/                  workspace_health_check.cpp
src/gui/                                document.cpp, document.h
tests/gui/                              test_mg4049_damaged_song_guard.cpp
```

**Structure Decision**: wording and report in the Qt-free core, the file check beside the other file checks, the commands only
choose the answer.

## Complexity Tracking

No violation.
