# Implementation Plan: A file that another program holds is waited for, not called damaged

**Branch**: `feat/mg-4856-opening-is-safe` (MG-4859) | **Date**: 2026-12-26 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4859-mg-4859-held-files-wait/spec.md`; research SWEEP-Z, Z-3 and Z-5.

## Summary

MG-5245's shared wait gets three users that it lacked: opening a song file, the three remaining exports, and the removal of an old backup. When the
database engine can't read a song file, the program asks the system why, and answers with the cause.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang for Linux and macOS CI)

**Primary Dependencies**: `mg_platform` (the code for one operating system), mg_core, mg_workspace_qt, the studio, the command line programs

**Storage**: no new file and no new field

**Testing**: CTest; files held by the test itself, planted answers for online-only files, offscreen window tests

**Target Platform**: Windows x64 (record), Linux and macOS (development CI)

**Project Type**: desktop studio and command line programs over a Qt-free core library

**Performance Goals**: no added time when nothing holds the file

**Constraints**: no second wait beside MG-5245's; the window's thread never waits longer than 1 s for one hold; mg_core stays Qt-free

**Scale/Scope**: 13 source files, 2 headers, 1 guide, 3 new test files

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| I Native toolchains | C++ and CMake only; the platform difference lies in the platform seam | pass |
| II Local-first, offline, deterministic core | no network; the bytes that are written stay the same | pass |
| III Safe optional integrations | the tool server waits and refuses in the same way | pass |
| IV Verified MIDI correctness | a refused save leaves the old file, compared by its fingerprint | pass |
| V Proportionate verification | 9 tests, red with the code before the feature | pass |
| VI Honest quality | no real scanner or OneDrive was tried, and the spec says so | pass |
| VII Provenance and privacy | nothing leaves the computer | pass |
| Studio 2.0 | the waits of bookings are unchanged, saves stay atomic | pass |

Post-design re-check: unchanged, pass.

## Design by FR

| FR | Where | Change |
|---|---|---|
| FR-001, FR-004 | `include/midigenesis/core/platform.h`, `src/platform/platform.cpp` | a scope with the limit for what a person started: 5 s, on the window's thread 1 s |
| FR-002, FR-003 | `src/platform/platform.cpp`, `platform_windows.cpp`, `platform_posix.cpp` | the question how a file can be read now, with a test switch for "only online" |
| FR-001 to FR-003 | `src/workspace_qt/project_lock.cpp` and its header, `src/cli_ws/ws_cli.cpp`, `src/cli_ws/studio_host.cpp`, `src/cli_ws/mcp_main.cpp`, `src/cli/studio/studio_core.cpp` | one open that waits and names the cause; exit code 7 for held |
| FR-001 to FR-003, FR-006 | `src/gui/document.cpp` | the check beside the window's thread and the opening after it use that open |
| FR-004 | `src/export/production_midi.cpp`, `src/export/visual.cpp`, `src/cli_ws/ws_cli.cpp`, `src/workspace/backup_schedule.cpp`, `src/platform/platform.cpp` | the folder renames and the `.bak` copy use the shared wait |
| FR-005 | `src/core/project.cpp`, `src/midi/smf.cpp` | the texts keep the reason "another program has it open" |
| FR-007 | - | no limit of MG-5245 is changed |
| FR-008 | `docs/cli/README.md` | the two refusals |

## Project Structure

### Documentation (this feature)

```text
specs/4859-mg-4859-held-files-wait/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/held-files.md
└── checklists/
```

### Source Code (repository root)

```text
src/platform/  src/workspace/backup_schedule.cpp  src/workspace_qt/project_lock.cpp  src/export/  src/core/project.cpp  src/midi/smf.cpp
src/cli_ws/  src/cli/studio/studio_core.cpp  src/gui/document.cpp
tests/support/held_file.h (MG-5245's, unchanged)
tests/core_standalone/mg4859_held_exports_check.cpp
tests/cli/ws_provider/test_mg4859_held_song.cpp
tests/gui/test_mg4859_held_files.cpp
```

**Structure Decision**: the wait stands in the platform seam, because only there the system's answers are known.

## Complexity Tracking

No violation.
