# Implementation Plan: Open a song folder that is not in the recent list (MG-2446)

**Branch**: `feat/r7-g029-song` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2446-mg-2446-extends-mg-334-library-integration/spec.md`

## Summary

A Qt-free folder check, `mg::ws::checkSongFolder(path, markerFile)`, classifies a picked folder (song, inside a song,
importable files, not a song, missing, a file) from names only and returns a reason code and one sentence. The
`midigenesis_ws library opened FOLDER` command runs it before it reads the song, refuses wrong kinds with exit 7 (3 for a
missing folder) and leaves the library file untouched; for a song folder it keeps MG-334's `recordOpened`, which already
updates a moved identity in place. The open-project dialog (src/gui, slot 8) will call the same check: a split.

## Technical Context

**Language/Version**: C++20

**Primary Dependencies**: mg_core workspace module (std::filesystem only for the check); `midigenesis_ws` CLI
(src/cli_ws/ws_cli.cpp, `cmdLibrary`); the song marker file name `kDatabaseFileName` from workspace_qt, passed in by the CLI.

**Storage**: the library file (mg.workspace.library/1), unchanged format.

**Testing**: `mg2446_open_outside_recent` in `mg_qt_tests` (tests/workspace_qt), test `backlog.r8_173.ac01`.

**Target Platform**: Windows x64 of record; Linux, macOS.

**Project Type**: desktop app with CLI; core + CLI only.

**Performance Goals**: at most 8 parent lookups and one directory listing per check.

**Constraints**: the check opens no song and takes no lock; sentences carry folder names only; offline.

**Scale/Scope**: one header, one source, one CLI branch, one test program.

## Constitution Check

- II core Qt-free: the check takes the marker name as a parameter; no Qt include. PASS
- III modular: workspace module + CLI; the GUI wiring stays in the GUI module (split). PASS
- IV originals never overwritten: the check is read-only; the library is written only for a song folder. PASS
- V/VII: focused test with a planted revert; no paths in sentences. PASS

Re-check after design: PASS. Complexity Tracking: none.

## Project Structure

### Documentation (this feature)

```text
specs/2446-mg-2446-extends-mg-334-library-integration/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/song-folder-check.md
└── tasks.md (speckit-tasks)
```

### Source Code (repository root)

```text
include/midigenesis/workspace/song_folder_check.h
src/workspace/song_folder_check.cpp
src/cli_ws/ws_cli.cpp                       # cmdLibrary "opened": run the check first
tests/workspace_qt/mg2446_open_outside_recent.cpp
tests/qt/CMakeLists.txt                     # backlog.r8_173.ac01
docs/cli/README.md                          # library opened: the new refusals
```

**Structure Decision**: existing layout.
