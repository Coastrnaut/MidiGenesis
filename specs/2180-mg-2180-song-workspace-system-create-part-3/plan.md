# Implementation Plan: Tiered thinning of scheduled song backups

**Branch**: `feat/g008-workspace` | **Date**: 2026-12-19 | **Spec**: [spec.md](spec.md)

**Input**: Feature specification from `specs/2180-mg-2180-song-workspace-system-create-part-3/spec.md`

## Summary

The MG-348 backup policy gets an optional list of retention tiers. The pure rotation planner gains a planning time; when
tiers are set, step 1 of the planner (the keep count) is replaced by tier thinning: each scheduled backup falls into the
first tier whose window covers its age, the newest backup per spacing interval stays and the rest are tried for removal
through the existing uniqueness guard (a backup holding a version id found nowhere else stays and is counted). The quota
step is unchanged. With no tiers the planner is byte-for-byte the old one.

## Technical Context

**Language/Version**: C++20 (mg_core, Qt-free)
**Primary Dependencies**: `workspace/backup_schedule.h` (BackupPolicy, RotationInput, planRotation, BackupScheduler)
**Storage**: none; nothing new is stored, the planner reads manifests already listed
**Testing**: new core check `tests/core_standalone/workspace_backup_thinning_check.cpp`, CTest
`backlog.cap_0542c.ac01_thin_backup_retention_tiers`; existing `core.workspace_backup_schedule_standalone` unchanged
**Target Platform**: Windows x64 of record; same code on Linux and macOS
**Project Type**: desktop application with a Qt-free core
**Performance Goals**: O(n^2) in the number of backups as today (n is at most a few hundred)
**Constraints**: core Qt-free; error code `ws.backup.policy` reused; no stored format change
**Scale/Scope**: 1 header, 1 source, 1 new check, 1 CMake registration

## Constitution Check

*GATE: passed before research and again after design.*

- Single song workspace service: the planner is pure; removal still happens only in BackupScheduler::rotate.
- No silent deletion of unique history: the existing uniqueness guard decides every removal; the test plants a unique
  holder in a thinned bucket.
- Qt-free core, offline, deterministic: yes (time is passed in).

No violation to justify.

## Project Structure

```text
include/midigenesis/workspace/backup_schedule.h   BackupTier, BackupPolicy::tiers, RotationInput::now, kMaxBackupTiers
src/workspace/backup_schedule.cpp                 tier validation, tier thinning step, scheduler passes now
tests/core_standalone/workspace_backup_thinning_check.cpp   new check with an independent oracle
tests/workspace_saving.cmake                      registers backlog.cap_0542c.ac01_thin_backup_retention_tiers
```

**Structure Decision**: extend the existing planner instead of a second planner so the quota step and the uniqueness
guard stay one code path.

## Complexity Tracking

None.
