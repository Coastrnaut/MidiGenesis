# Tasks: MG-348 Backup scheduling

**Input**: spec.md, plan.md, research.md, data-model.md, contracts/backup-schedule.md
**Tests**: required (test-first; red phase in `.autonomy/evidence/MG-348/`)

## Phase 1: Setup

- [X] T001 Register `core.workspace_backup_schedule_standalone` (tests/core_standalone/workspace_backup_schedule_check.cpp) in tests/workspace_saving.cmake; `test_studio_backup` (tests/gui/test_studio_backup.cpp, globbed) RUN_SERIAL
- [X] T002 Research note docs/round3/research/mg-348-backup-scheduling.md; sources S702, S703 in docs/research/sources.json, docs/research/source-register.md, docs/round3/research/research-review.md

## Phase 2: Foundational

- [X] T003 Header include/midigenesis/workspace/backup_schedule.h per contracts/backup-schedule.md (intervalHours "1..168", keepScheduled "1..365", quotaBytes "16 MiB..1 TiB"; ws.backup.policy) with a stub src/workspace/backup_schedule.cpp

## Phase 3: User Story 1 - daily backups with safe rotation (P1)

- [X] T004 [US1] Core test: validateBackupPolicy bounds; planRotation table (keep count, quota oldest first, unique version id kept and counted in keptUnique, named/manual/unreadable never removed, newest scheduled never removed, bytesAfter/overQuota); independent oracle: every removed backup's version ids ⊆ live ∪ kept, in tests/core_standalone/workspace_backup_schedule_check.cpp
- [X] T005 [US1] Core test: scheduler with the scripted snapshot store and simulated clock over 10 days (one scheduled backup per day, catch-up after a missed day, clock backwards no extra backup, keep=3), in tests/core_standalone/workspace_backup_schedule_check.cpp
- [X] T006 [US1] Red phase log .autonomy/evidence/MG-348/red-phase.log
- [X] T007 [US1] Implement planRotation, BackupScheduler::tick/refresh/status in src/workspace/backup_schedule.cpp (removal only of listed folders under the policy root; FR-010 removal failure stops and is shown)

## Phase 4: User Story 2 - named backups (P1)

- [X] T008 [US2] Core test: backupNow(Named, label) survives many rotations; label "1..120 bytes, no control characters" (empty refused for named), in tests/core_standalone/workspace_backup_schedule_check.cpp
- [X] T009 [US2] Implement backupNow in src/workspace/backup_schedule.cpp

## Phase 5: User Story 3 - visible status (P1)

- [X] T010 [US3] Core test: injected write failure sticky across ticks until a later success; over-quota with nothing deletable reported; describeBackupStatus has no path, in tests/core_standalone/workspace_backup_schedule_check.cpp
- [X] T011 [US3] Studio: scheduler in src/gui/document.h/.cpp (attach creates it with QSettings policy, default root `<workspace>/backups`); src/gui/mainwindow.h/.cpp File > Back Up Now / Create Named Backup... / Backup Status..., 60 s tick timer, status label `backupStatusLabel` with accessible name
- [X] T012 [US3] Qt test tests/gui/test_studio_backup.cpp: Back Up Now creates a verified backup and updates the label; named backup label in manifest; a file in place of the backup folder → failure shown in label and status text; actions findable by object name

## Phase 6: Polish

- [X] T013 Regenerate docs/round3/ux/inventory.json/.md with scripts/ux_inventory.py generate
- [X] T014 Release build, targeted ctest (backup, studio, ux, docs, governance), core build + core ctest; logs in .autonomy/evidence/MG-348/

## Dependencies

Setup → Foundational → US1 → US2 → US3 → Polish (tests before implementation within each story).

## Optional real validation (not claimed)

- Multi-day wall-clock operation with the studio left open; backups on removable media.

## Phase 7: Convergence

- [X] T015 Test a rotation whose folder removal fails (a file of an old scheduled backup held open): the status shows ws.backup.prune, the folder stays listed, a later run removes it, in tests/core_standalone/workspace_backup_schedule_check.cpp per FR-010 (partial)
