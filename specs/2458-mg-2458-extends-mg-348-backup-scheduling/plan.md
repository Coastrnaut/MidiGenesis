# Implementation Plan: Scheduled backups keep unpromoted edit branches; restoring a snapshot keeps the live edit

**Branch**: `feat/r7-g027-song` | **Date**: 2026-12-22 | **Spec**: [spec.md](spec.md)
**Input**: Feature specification from `specs/2458-mg-2458-extends-mg-348-backup-scheduling/spec.md`

## Summary

Test-only residual of MG-348. The backup scheduler (MG-348), backup (MG-347), restore as a new workspace (MG-349) and
restore inside the live song (MG-386) already exist. One SQLite-backed check program proves AC-1 and AC-2 on real
workspace files and catches the planted fault of FR-007. No product code, schema, golden or fixture changes (FR-006).
If a case fails because of a product gap, the gap is named here and fixed in a separate scoped task.

## Technical Context

**Language/Version**: C++20 (MSVC, Ninja presets)
**Primary Dependencies**: mg_core (workspace service, backup, backup scheduler, rotation planner, restore, revision
restore, document bridge), mg_workspace_qt (SQLite store), Qt6::Core (temporary folders only)
**Storage**: SQLite workspace files in a QTemporaryDir
**Testing**: CTest through the multi-call runner `mg_qt_tests`; tests `backlog.r8_185.ac01` and `backlog.r8_185.ac02`
**Target Platform**: Windows x64 (primary), Linux and macOS CI
**Project Type**: desktop application libraries; test-only change
**Performance Goals**: each case under 5 s (CTest timeout 300 s)
**Constraints**: offline, no provider, fixed ids and clock (the test passes tick times), no writes outside the temporary folder
**Scale/Scope**: one test source, one registration block

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

- Qt-free core (Principle on mg_core): no change to mg_core; the program links mg_core and mg_workspace_qt. PASS.
- Single durable Song Workspace Service: every edit goes through WorkspaceService and DocumentBridge. PASS.
- Backups never prune unique revisions; a restore never overwrites newer work: these are the properties under test. PASS.
- Offline default, no provider: none used. PASS.
- Historical fixtures and goldens byte-identical: nothing changes. PASS.
- Spec Kit per MG id: this folder. PASS.

Post-design re-check: unchanged, PASS.

## Project Structure

### Documentation (this feature)

```text
specs/2458-mg-2458-extends-mg-348-backup-scheduling/
├── plan.md
├── research.md
├── data-model.md
├── quickstart.md
├── contracts/branch-backup-check.md
├── checklists/
└── tasks.md
```

### Source Code (repository root)

```text
tests/workspace_qt/mg2458_branch_backup.cpp   # cases ac01, ac02
tests/qt/CMakeLists.txt                       # registration beside the MG-2457 block (shared file)
```

**Structure Decision**: same pattern as MG-2457 (`tests/workspace_qt/mg2457_backup_restore.cpp`).

## Design

- **ac01** (US1, FR-001..003, SC-001/002):
  - Build the song on main, create the draft branch "idea", and set up a scheduler with a 1-hour interval and the
    default keep count (7).
  - Three times: edit "idea", then tick at t0 + k h. Each tick returns a backup whose manifest lists "idea" with the live
    head and every version made on it so far. A tick at t0 + 2 h + 1 min returns no backup.
  - Restore the newest backup as a new workspace: the "idea" head id and content hash equal live.
  - Plan the rotation with keep count 2 over the listed backups: the planted control (every version live) removes the
    oldest backup; the guarded case (the first "idea" version removed from the live versions and the newer backups'
    lists) keeps it with keptUnique >= 1. Each case uses its own copy of the planner input.
- **ac02** (US2, FR-004/005, SC-003):
  - Live song with main and "idea". Manual backup (snapshot S, main head hS), then edit E on main.
  - Restore as a new workspace: live summary and main head unchanged; restored main head is hS.
  - Restore hS inside the live song through a DocumentBridge on main: one version added, content hash equal to hS, E in
    history, "idea" head unchanged. One undo: content hash equals E's.
- **Planted fault (FR-007)**: the ledger plant "MG-348 behaviour reverted to its passed state" is shown by the control
  plan in ac01 (the guard decides) and by the E-in-history and undo checks in ac02. The implement step also runs a
  temporary local revert of the guard input to show ac01 fails, and reverts it.

## Complexity Tracking

None.
