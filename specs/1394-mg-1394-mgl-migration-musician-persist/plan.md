# Implementation Plan: Restore the copy made before a file upgrade (MG-1394)

**Branch**: `feat/g-sound-routing` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

MG-349's restore already copies a checked backup into a staging folder, opens it (upgrading it there), checks it and
renames it into place. A safety copy (MG-352) differs only in its manifest. The restore is split into "check the source"
and "make the new folder": a new check accepts a `mg.migration-backup/1` folder, the second half is shared. One entry point
picks the check from the manifest's schema, and the studio action and the command line call it. The studio action first
lists the safety copies of the open song; Backup Status names them.

## Technical Context

**Language/Version**: C++20; Qt 6 Widgets for the studio action
**Primary Dependencies**: mg_core (Qt-free restore), mg_workspace_qt (store opener), mg_gui; no new dependency
**Storage**: SQLite song file; no schema change; safety copies are only read
**Testing**: Qt test `tests/gui/test_restore_upgrade_copy.cpp` (offscreen) on the committed archive written by an older
build (`tests/fixtures/r6/archive/v1-main-01.mgarchive`, file version 10), unpacked into a temporary folder; existing
`test_studio_backup`, `test_workspace_migration`, `core.workspace_restore*` and the command-line restore tests
**Target Platform**: Windows x64 (record), Linux and macOS dev
**Performance Goals**: listing reads only manifests and file sizes
**Constraints**: no new window or action; nothing below `migration-backups` is ever written
**Scale/Scope**: 7 source files, 1 test file, 1 CMake block

## Constitution Check

- II Qt-free core: the check, the list and the restore live in mg_core. PASS
- Studio 2.0 durability: staging folder plus rename; no overwrite; the copy is never opened writable. PASS
- V Proportionate verification: one end-to-end test on a really old file, with fail checks. PASS
- VII Privacy: messages carry no paths. PASS

## Project Structure

```text
include/midigenesis/workspace/migration_safety.h, src/workspace/migration_safety.cpp   listMigrationCopies, text for status
include/midigenesis/workspace/restore.h, src/workspace/restore.cpp                     restoreCopyAsNewWorkspace
src/gui/document.h, src/gui/document.cpp                                               safety copies in the status text
src/gui/mainwindow.cpp                                                                 list before the folder choice
src/cli_ws/ws_cli.cpp                                                                  restore accepts a safety copy
tests/gui/test_restore_upgrade_copy.cpp, tests/qt/CMakeLists.txt                       acceptance test
```

## Complexity Tracking

None.
