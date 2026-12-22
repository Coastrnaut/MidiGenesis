# Tasks: Scheduled backups keep unpromoted edit branches; restoring a snapshot keeps the live edit (MG-2458)

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/branch-backup-check.md

## Phase 1: Setup

- [ ] T001 Create tests/workspace_qt/mg2458_branch_backup.cpp. Include the deterministic id generator and clock (as in mg2457_backup_restore.cpp), the `Open` struct, `openFile`, a two-track song, the `edit(service, branch, ...)` helper, and `branchView(service, branch)` returning the head id, the head content hash and the version-id set from history (data-model BranchView). Add the case dispatcher `ac01|ac02` with usage exit 2.

## Phase 2: User Story 1 - Scheduled backups keep an unpromoted edit branch (P1)

**Independent test**: `backlog.r8_185.ac01`

- [ ] T002 [US1] In tests/workspace_qt/mg2458_branch_backup.cpp, write case ac01:
  - Set up main with an edit and the Draft branch "idea".
  - Create a BackupScheduler with intervalHours 1 and the default keep count. Three times, edit "idea" and then `tick(t0 + k h)`.
  - Each tick returns a backup whose manifest lists "idea" with the live head and holds every "idea" version so far.
  - `tick(t0 + 2 h + 1 min)` returns nullopt and the backup count stays 3.
- [ ] T003 [US1] In the same file, extend ac01:
  - Restore the newest backup as a new workspace. The restored "idea" head id and content hash equal live.
  - Then run `planRotation` with keepScheduled 2 over `listBackups`.
  - Planted control (all versions live): the oldest backup is in `remove`.
  - Guarded case (the first "idea" version is left out of the live versions and out of the newer listings): the oldest backup is not in `remove` and `keptUnique` is at least 1.
  - Print `mg2458_branch_backup ac01: OK ...`.

## Phase 3: User Story 2 - Restoring a snapshot keeps the live edit (P1)

**Independent test**: `backlog.r8_185.ac02`

- [ ] T004 [US2] In tests/workspace_qt/mg2458_branch_backup.cpp, write case ac02:
  - Take a manual backup at hS (main head), then make edit E on main.
  - Restore as a new workspace: the live summary and main head (E) are unchanged, and the restored main head is hS.
  - `restoreVersion` through a DocumentBridge on main adds exactly 1 version with hS's content hash. E stays in main's history and the "idea" head is unchanged.
  - One `undo()` brings back E's content hash.
  - Print `mg2458_branch_backup ac02: OK ...`.

## Phase 4: Polish

- [ ] T005 Register `mg2458_branch_backup` in tests/qt/CMakeLists.txt beside the MG-2457 block. Use backlog.r8_185.ac01/ac02, PASS_REGULAR_EXPRESSION `mg2458_branch_backup ${case}: OK`, TIMEOUT 300, and the offscreen ENVIRONMENT.
- [ ] T006 Reconfigure, build `mg_qt_tests` through the build token, and run `^backlog\.r8_185\.ac0[12]$` together with the backup, restore and schedule suites and `^backlog\.r8_184\.`. All must pass.

## Dependencies

T001 → T002 → T003. T001 → T004. T005 needs T002-T004. T006 is last. US1 and US2 share one file, so no [P].

## Implementation Strategy

US1 is the MVP. US2 follows in the same program. Both are test-only, with no product change unless a case shows a gap.
