# Tasks: Tiered thinning of scheduled song backups (MG-2180)

**Input**: spec.md, plan.md, data-model.md, contracts/tiered-thinning.md
**Tests**: requested by the acceptance (`backlog.cap_0542c.ac01_thin_backup_retention_tiers`).

## Phase 1: Foundational

- [X] T001 Add `BackupTier {windowHours, spacingHours}`, `kMaxBackupTiers = 8`, `kMaxBackupTierWindowHours = 87600`,
  `BackupPolicy::tiers` and `RotationInput::now` in include/midigenesis/workspace/backup_schedule.h, with header comment
  naming MG-2180 and the contract
- [X] T002 Extend `validateBackupPolicy` in src/workspace/backup_schedule.cpp: "at most 8 tiers", "window 1..87600 hours",
  "windows strictly increase", "spacing 1..window" refused with `ws.backup.policy`

## Phase 2: User Story 1 + 2 - tiered thinning that keeps unique history (P1)

**Independent test**: the new core check over the fixed fixture of SC-001 and the planted unique holders.

- [X] T003 [US1] In `planRotation` (src/workspace/backup_schedule.cpp) replace step 1 by tier thinning when
  `policy.tiers` is non-empty: newest scheduled always kept; tier = first window covering age (age clamped at 0);
  bucket = floor(createdAt / spacing); newest per (tier, bucket) stays; candidates oldest first through `tryRemove`
- [X] T004 [US1] Pass the tick time as `RotationInput::now` in `BackupScheduler::rotate` (src/workspace/backup_schedule.cpp)
- [X] T005 [P] [US1] [US2] New check tests/core_standalone/workspace_backup_thinning_check.cpp: fixture of SC-001,
  independent oracle (recomputes the kept set from FR-003), unique holder in a thinned bucket kept and counted, two
  unique holders in one bucket both kept, a future-dated backup in tier 1, named/manual/unreadable never removed, policy
  refusals, determinism (two runs equal); prints `workspace_backup_thinning_check: OK`
- [X] T006 [US1] Register `backlog.cap_0542c.ac01_thin_backup_retention_tiers` in tests/workspace_saving.cmake (mg_core_tests
  program `workspace_backup_thinning_check`, PASS_REGULAR_EXPRESSION, TIMEOUT 300)

## Phase 3: User Story 3 - no tiers, no change (P2)

- [X] T007 [US3] No-tier case in the new check: plan equals the keep-count plan for the same input; existing
  `core.workspace_backup_schedule_standalone` passes unchanged

## Phase 4: Polish

- [X] T008 Build mg_core_tests and run `ctest -R "backlog.cap_0542c|core.workspace_backup_schedule"`; planted fault
  (guard bypassed) observed failing once, then restored (2026-12-19: the check failed at
  workspace_backup_thinning_check.cpp:182, the victim backup was removed; restored and passing)

## Dependencies

T001 -> T002 -> T003 -> T004; T005 can be written beside T003; T006 after T005; T007 inside T005's file; T008 last.
MVP: Phase 1-2.
