# Implementation Plan: MG-348 Backup scheduling

**Branch**: `worktree-agent-a9d39b3f4f9744adb` | **Date**: 2026-12-01 | **Spec**: [spec.md](spec.md)

## Summary

Qt-free `backup_schedule.h`: `BackupPolicy` (enabled, interval 1..168 h, keep 1..365, quota 16 MiB..1 TiB, root) with
validation; a pure `planRotation` that, given the listed backups (MG-347 `listBackups`), their folder sizes and the live
version ids, picks scheduled backups to remove (beyond the keep count or over the quota, oldest first) only when every
version id of the backup is present in the live song or in a kept backup; manual, named and unreadable backups are
never candidates. `BackupScheduler` (clock passed in, no timer of its own) creates a scheduled backup when due
(`tick(now)`), manual and named backups on request (`backupNow`), rotates after each success, and keeps a
`BackupStatus` (last success, sticky last failure, next due, count, bytes, quota, over-quota, pruned ids, kept-unique
count). `describeBackupStatus` gives one plain sentence. The studio's `StudioDocument` owns a scheduler for an attached
workspace (default root `<workspace>/backups`, policy from QSettings `backup/*`); `MainWindow` ticks it at attach and
every 60 s, adds File > Back Up Now, File > Create Named Backup..., File > Backup Status..., and a status-bar label with
an accessible name.

## Technical Context

**Language/Version**: C++20, MSVC /W4 /WX; Qt 6 Widgets (studio only)
**Primary Dependencies**: MG-347 `createBackup`, `listBackups`, `StoreOpener`; `SqliteWorkspaceStore` opener in the
studio; QSettings for per-user policy
**Storage**: backup folders only; no migration; nothing written to the live song
**Testing**: `core.workspace_backup_schedule_standalone` (policy bounds; planRotation table: keep count, quota, unique
history kept, named/manual/invalid never removed, oldest first; scheduler with a scripted snapshot store and simulated
clock over 10 days: one backup per day, catch-up after a missed day, clock going backwards, rotation to keep=3, named
backup survives, injected write failure sticky until the next success, over-quota visible with nothing deleted);
`test_studio_backup` (Qt, real SQLite workspace: Back Up Now creates a verified backup and updates the status label;
named backup with label; an unwritable location (a file in place of the folder) shows the failure in the status label
and the status dialog text; actions have object names and are reachable from the File menu)
**Target Platform**: Windows x64 | **Constraints**: no network; never deletes named/manual/unknown backups; no user
text in paths

## Constitution Check

| Principle | Status |
|---|---|
| I Native toolchain | Pass |
| II Qt-free, offline core | Pass: policy, rotation, scheduler in mg_core; studio wiring in mg_gui |
| III Modular | Pass |
| IV Bounded input | Pass: policy ranges, label bound (MG-347) |
| V Test-first | Pass |
| VI Honest evidence | Pass: simulated clock labelled; no multi-day wall-clock claim |
| VII Privacy | Pass: transcripts scrubbed (MG-347 default); no paths in status text |
| Studio 2.0 durability | Pass: no silent deletion of unique history |

Post-design re-check: pass.

## Interfaces

See [contracts/backup-schedule.md](contracts/backup-schedule.md) and [data-model.md](data-model.md).

## Project Structure

```text
include/midigenesis/workspace/backup_schedule.h, src/workspace/backup_schedule.cpp (new)
src/gui/document.h/.cpp (scheduler per attached workspace), src/gui/mainwindow.h/.cpp (actions, timer, status label)
tests/core_standalone/workspace_backup_schedule_check.cpp, tests/gui/test_studio_backup.cpp (new)
tests/workspace_saving.cmake; docs/round3/research/mg-348-backup-scheduling.md (S702, S703); UX inventory regenerated
```
