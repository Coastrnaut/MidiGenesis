# Implementation Plan: The upgrade of a song and its safety copy are named

**Branch**: `feat/mg-4909-older-format-not-damaged` (MG-4911) | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4911-mg-4911-upgrade-is-named/spec.md`; research R291, findings F3 and F5.

## Summary

The song store already keeps what its upgrade did (`migrationBackup()`: formats and folder). The three places where a command
line program opens a song for writing read it and print one sentence on the error stream. The refusal of a reading open gets a next
step. The import skips the two version-0 fields that it did apply.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang for Linux and macOS CI)

**Primary Dependencies**: mg_core (Qt-free: wording, import), mg_workspace_qt (the song file), mg_ws_cli and the tool server

**Storage**: none new

**Testing**: CTest, `tests/cli/ws_provider/test_mg4909_older_format.cpp` (slot upgradeIsNamed) and
`tests/core_standalone/workspace_legacy_import_check.cpp`

**Target Platform**: Windows x64 (record), Linux and macOS (development CI)

**Project Type**: command line programs over a Qt-free core library

**Performance Goals**: none; one sentence per upgrade

**Constraints**: standard output, exit codes and the upgrade itself stay as they are; mg_core stays Qt-free

**Scale/Scope**: 7 source files with their headers, 2 test files, 1 guide

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| I Native toolchains | C++ and CMake only | pass |
| II Local-first, offline, deterministic core | no network; the wording is a pure function | pass |
| III Safe optional integrations | none touched | pass |
| IV Verified MIDI correctness | the import applies the same tempo as before | pass |
| V Proportionate verification | one test per user story, three plants | pass |
| VI Honest quality | a false loss line goes, a real one says what is used instead | pass |
| VII Provenance and privacy | the note names a folder of the person's own song, locally | pass |
| Studio 2.0 | upgrade and safety copy unchanged | pass |

Post-design re-check: unchanged, pass.

## Design by FR

| FR | Where | Change |
|---|---|---|
| FR-001 | `src/cli_ws/ws_cli.cpp` (openForWrite), `src/cli_ws/studio_host.cpp` with `src/cli/studio/studio_core.cpp`, `src/cli_ws/mcp_main.cpp` | print the note after an open that upgraded |
| FR-002 | the same | error stream only |
| FR-003 | `src/workspace/migration_safety.cpp` (upgradeDoneText) | one wording for all programs |
| FR-004 | `src/workspace_qt/sqlite_store.cpp` | the refusal `ws.store.read_only` for an older song |
| FR-005 | `src/workspace/legacy_import.cpp` | `/bpm` and `/ppq` of version 0 |
| FR-006 | `docs/architecture/README.md` | note and restore |

## Project Structure

### Documentation (this feature)

```text
specs/4911-mg-4911-upgrade-is-named/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md  converge.md
├── contracts/upgrade-note.md
└── checklists/
```

### Source Code (repository root)

```text
src/cli_ws/                     ws_cli.cpp, studio_host.cpp, mcp_main.cpp
src/cli/studio/                 studio_core.h, studio_core.cpp
src/workspace/                  migration_safety.cpp, legacy_import.cpp
src/workspace_qt/sqlite_store.cpp
tests/cli/ws_provider/          test_mg4909_older_format.cpp
tests/core_standalone/          workspace_legacy_import_check.cpp
```

**Structure Decision**: one wording in the core, printed by each program that opens for writing.

## Complexity Tracking

No violation.
