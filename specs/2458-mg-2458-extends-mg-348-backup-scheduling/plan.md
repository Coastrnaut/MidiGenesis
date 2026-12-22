# Implementation Plan: Scheduled backups keep unpromoted edit branches; restoring a snapshot keeps the live edit

**Branch**: `feat/r7-g027-song` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Test-only residual of MG-348. The scheduler (MG-348), backup (MG-347), restore as a new workspace (MG-349) and restore
inside the live song (MG-386) already exist. One SQLite-backed check program proves AC-1 and AC-2 on real workspace
files. No product code, schema, golden or fixture changes (FR-006). If a case fails because of a product gap, the gap is
named here and fixed in a separate scoped task.

## Technical Context

**Language/Version**: C++20 (MSVC, Ninja presets)
**Primary Dependencies**: mg_core (workspace service, backup, backup scheduler, restore, revision restore, document bridge),
mg_workspace_qt (SQLite store, `sqliteStoreOpener()`), Qt6::Core (temporary folders only)
**Storage**: SQLite workspace files in a QTemporaryDir
**Testing**: CTest, multi-call runner `mg_qt_tests`; tests `backlog.r8_185.ac01` and `backlog.r8_185.ac02`
**Target Platform**: Windows x64 (primary), Linux and macOS CI
**Project Type**: desktop app library; test-only change
**Performance Goals**: each case under 5 s (timeout 300 s)
**Constraints**: offline, no provider, fixed ids and clock, no writes outside the temporary folder
**Scale/Scope**: one new test source, one registration block

## Constitution Check

- Qt-free core: no change to mg_core; the Qt program links mg_core and mg_workspace_qt only. PASS.
- Single durable store: all edits go through WorkspaceService and DocumentBridge. PASS.
- Deleting a backup never removes musical work, and a restore never overwrites a newer edit: these are the properties
  under test. PASS.
- Offline default, no provider: none used. PASS.
- Byte-identical goldens and workspaces: nothing changes. PASS.

## Project Structure

```text
tests/workspace_qt/mg2458_branch_backup.cpp   # new: cases ac01, ac02
tests/qt/CMakeLists.txt                       # registration beside the MG-2457 block (shared file)
```

**Structure Decision**: same pattern as MG-2457 (`tests/workspace_qt/mg2457_backup_restore.cpp`).

## Design

- **ac01**:
  - Build the song on main, create the draft branch "idea", and set up a BackupScheduler with a 1-hour interval and the
    default keep count.
  - Three times: edit "idea", then `tick(t0 + k h)`. Each tick returns a backup, and its manifest lists "idea" with the
    live head and every version made on it so far.
  - One `tick(t0 + 2 h + 1 min)` must return nullopt.
  - Restore the newest backup as a new workspace. The "idea" head id and content hash must equal live.
  - Call `planRotation` with keep count 2 over `listBackups`:
    - Planted control: the live versions include every version, so the oldest backup is in `remove`.
    - Guarded case: the first "idea" version is removed from the live versions and from the newer backups' listed
      versions, so only the oldest backup holds it. The oldest backup is then not in `remove`, and `keptUnique` is at
      least 1.
  - The guarded case and the control each use their own copy of the planner input.
- **ac02**:
  - Live song with main and "idea". Take a manual backup (snapshot S, main head hS), then make edit E on main.
  - Restore as a new workspace: the live summary and main head are unchanged and the restored main head is hS.
  - Attach a DocumentBridge on main and call `restoreVersion(bridge, hS, "restore")`:
    - one version is added, with content hash equal to hS;
    - E is in history;
    - the "idea" head is unchanged.
  - `bridge.undo()`: the content hash equals E's.

## Complexity Tracking

None.
