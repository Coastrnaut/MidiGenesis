# Implementation Plan: Strict restore refuses; salvage restore keeps intact versions and lists the lost ones

**Branch**: `feat/spec-ahead-2` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)

## Summary

Strict restore is unchanged: `restoreBackupAsNewWorkspace` (`include/midigenesis/workspace/restore.h`,
`src/workspace/restore.cpp:264`) already refuses on the first unreadable version (`decodeAllVersions`, restore.cpp:45,
`ws.restore.content`) and leaves no folder. The acceptance check proves that again on the planted song. New:
`ws::salvageAsNewWorkspace(sourceDatabase, targetDirectory, databaseFileName, open, now)` in a new
`src/workspace/salvage_restore.cpp`. It opens the source read-only (`StoreOpener(path, true)`), lists branches and
versions (`inventory`, `branches`, `graph`), classifies each version with `snapshotAt` plus the content check of
`verifyGraph(true)` (`service.h:323`), then builds the new song in a staging folder next to the target (the
`checkTarget` and staging-rename pattern of restore.cpp:82 and :167): `WorkspaceService::create`, then per branch in
fork order and per version in sequence order one stored copy of the kept version's envelope (kind restore, person,
reason "Salvaged version #N (<source id>)"), forks with `createBranchFromVersion`/`createBranch` from the nearest intact
ancestor, and one `workspace.salvaged` event in the last transaction; then the staging folder is renamed to the target.
The studio's choice and report view are an MG id of their own.

## Technical Context

**Language/Version**: C++20 (MSVC, GCC, Clang)
**Primary Dependencies**: none new; workspace service, StoreOpener, revision graph (MG-377), restore helpers
**Storage**: a new song folder; one new event kind `workspace.salvaged` (event payload only; no schema change)
**Testing**: QtTest `tests/workspace_qt/test_salvage_restore.cpp` (real SQLite and blob tampering as in
`test_fault_corruption.cpp:780-830`), registered in `tests/fault_storage.cmake` as
`backlog.cap_0229.ac06_salvage_lists_damaged_versions`
**Target Platform**: Windows x64 (record), Linux, macOS
**Project Type**: library (core) + GUI split
**Performance Goals**: one read and one commit per kept version (linear in versions)
**Constraints**: mg_core Qt-free; source opened read-only; nothing left behind on failure; no network
**Scale/Scope**: about 250 lines and one test (about 3 h; split noted in the spec Assumptions)

## Constitution Check

- Qt-free core: salvage in `src/workspace`; Qt only in the test. PASS
- Single durable Song Workspace Service, atomic validated commits: every kept version is written by
  the service's own store step (validation and base check as for any edit; no lock rule, FR-008) into the new song; the source is
  never opened writable. PASS
- No destructive default: strict stays the default; salvage is explicit, creates a new folder only, refuses an
  existing target. PASS
- Stored projects replay unchanged: the source is read only; kept versions carry the identical envelope. PASS
- Song kinds: workspace songs only; classic `.mgproj` has its own recovery. Locks travel inside each kept version. PASS
- Offline: no network object. PASS

## Project Structure

### Documentation (this feature)

```text
specs/1641-mg-1641-song-workspace-musician-persist-part-2-of-2-part-6/
├── plan.md, research.md, data-model.md, quickstart.md
├── contracts/salvage-restore.md
└── tasks.md
```

### Source Code (repository root)

```text
include/midigenesis/workspace/salvage_restore.h   LostVersion, SalvageReport, salvageAsNewWorkspace, kSalvagedEventKind
src/workspace/salvage_restore.cpp                 implementation (module glob, no CMake edit)
tests/workspace_qt/test_salvage_restore.cpp       acceptance test (strict refusal + salvage)
tests/fault_storage.cmake                         registration beside test_fault_corruption
```

**Structure Decision**: a separate file next to restore.cpp; restore.cpp's helpers it needs (`checkTarget`, staging
and rename) are moved into an internal header shared by both only if the implementer finds a copy would exceed 30
lines; otherwise small local copies keep restore.cpp untouched.

## Complexity Tracking

None.
