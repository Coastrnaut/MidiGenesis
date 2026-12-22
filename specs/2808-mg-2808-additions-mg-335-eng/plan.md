# Implementation Plan: MG-2808 Free space and last saved on the studio status bar

**Branch**: `feat/r7-g026-workspace` | **Date**: 2026-12-21 | **Spec**: [spec.md](spec.md)

## Summary

A pure core function `describeStorage(freeBytes, minFreeBytes, lastSaved, now)` in the MG-335 health module returns the
status sentence, the accessible sentence and the low flag (free space strictly below the margin). The studio adds a
`StorageStatusLabel` (QLabel, objectName `storageStatusLabel`, Tab focus, accessible name, no shortcut) on the status bar
beside the backup status; it reads the newest version from the attached workspace service (`assessHealth`, never writes)
and the free space from an injectable probe (default: the drive of the workspace folder), refreshes on every save state
change and every 60 seconds, hides without a workspace and posts the low-space warning to the status message once per
crossing.

## Technical Context

**Language/Version**: C++20, Qt 6 Widgets for the label | **Primary Dependencies**: MG-335 health (`assessHealth`,
`kDefaultMinFreeBytes`), StudioDocument (`workspaceService`, `workspaceFolder`, `saveStateChanged`) | **Storage**: none
(reads only) | **Testing**: core `tests/core_standalone/workspace_storage_status_check.cpp` as `core.workspace_storage_status`;
GUI `tests/gui/test_storage_status.cpp` (offscreen) with alias `backlog.cap_2808.ac01_studio_free_space_last_saved` |
**Target Platform**: Windows x64; Linux/macOS CI | **Constraints**: Qt-free core; no new Alt shortcut; text not colour only |
**Scale/Scope**: about 150 lines, two tests

## Constitution Check

| Principle | Status |
|---|---|
| II Qt-free core | Pass: describeStorage in mg_core; the label is mg_gui |
| V Verification | Pass: hand-written expected sentences; planted faults (margin off by one, missing warning) |
| Accessibility | Pass: Tab focus, accessible name with the same facts, words not colour, no shortcut |
| Workspace rules | Pass: reads only; the write guard is unchanged |

Post-design re-check: pass.

## Project Structure

```text
include/midigenesis/workspace/health.h   (StorageStatus, describeStorage)
src/workspace/health.cpp
src/gui/storage_status.h/.cpp            (new: StorageStatusLabel)
src/gui/mainwindow.cpp                   (install beside backupStatusLabel; refresh on the existing 60 s backup timer)
tests/core_standalone/workspace_storage_status_check.cpp (new), tests/workspace_import.cmake (register)
tests/gui/test_storage_status.cpp (new, globbed), tests/qt/CMakeLists.txt (backlog alias)
```

## Goldens

None changed. Status bar labels have no IA catalogue entries today (the save badge, branch badge and backup status have
none); the UX catalogue checks are run to confirm.
