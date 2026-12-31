# Implementation Plan: A song with an altered upgrade record is refused before anything in it changes

**Branch**: `feat/mg-4909-older-format-not-damaged` (MG-4947) | **Date**: 2026-12-25 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/4947-mg-4947-altered-steps-refused-first/spec.md`; research J4909, S2.

## Summary

The comparison of the recorded upgrade steps moves in front of the safety copy and the first step. The comparison after the upgrade stays
as a second guard. The studio's check before the upgrade becomes the whole check of an older song that MG-4909 added.

## Technical Context

**Language/Version**: C++20 (MSVC primary; GCC/Clang for Linux and macOS CI)

**Primary Dependencies**: mg_workspace_qt (the song file), mg_studio (the open in the window)

**Storage**: the song file; nothing new is stored

**Testing**: CTest. The command line is run in process on real files, the studio through its window off screen.

**Target Platform**: Windows x64 (record), Linux and macOS (development CI)

**Project Type**: desktop studio and command line program over a Qt-free core library

**Performance Goals**: one small query more for each upgrade; in the studio the date and data checks of MG-4909 come on top of the checks
it already makes

**Constraints**: no change for an intact older song and for songs of the current format

**Scale/Scope**: 2 source files, 2 test files, 1 guide

## Constitution Check

| Principle | Check | Result |
|---|---|---|
| I Native toolchains | C++ and CMake only | pass |
| II Local-first, offline, deterministic core | no network; mg_core untouched | pass |
| III Safe optional integrations | none touched | pass |
| IV Verified MIDI correctness | no music is read or written | pass |
| V Proportionate verification | one test per way of opening, two plants | pass |
| VI Honest quality | the refusal says that nothing was changed, and a test compares the bytes | pass |
| VII Provenance and privacy | no data leaves the song folder | pass |
| Studio 2.0 | a refused open never changes the song | pass |

Post-design re-check: unchanged, pass.

## Design by FR

| FR | Where | Change |
|---|---|---|
| FR-001, FR-002, FR-003 | `src/workspace_qt/sqlite_store.cpp` (recordedStepsMatch, openImpl) | compared after the format is known and before the safety copy; refusal with `ws.schema.pin` |
| FR-004 | `src/gui/document.cpp` (checkSongFile) | an older song gets olderFormat(); a file without tables gets the plain file check, as before |
| FR-005 | `docs/architecture/README.md` | section on schema upgrades |

## Project Structure

### Documentation (this feature)

```text
specs/4947-mg-4947-altered-steps-refused-first/
├── spec.md  plan.md  research.md  data-model.md  quickstart.md  tasks.md
├── contracts/refusal.md
└── checklists/
```

### Source Code (repository root)

```text
src/workspace_qt/sqlite_store.cpp
src/gui/document.cpp
tests/cli/ws_provider/test_mg4909_older_format.cpp
tests/gui/test_mg4049_damaged_song_guard.cpp
```

**Structure Decision**: one comparison in the song file's open, which every writing way uses; the studio only calls the existing check.

## Complexity Tracking

No violation.
