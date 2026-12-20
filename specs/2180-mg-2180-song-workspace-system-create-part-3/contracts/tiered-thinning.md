# Contract: tiered thinning (extends specs/348-mg-348-backup-scheduling/contracts/backup-schedule.md)

`validateBackupPolicy`: refuses with `ws.backup.policy` when there are more than 8 tiers, a window outside 1..87600 hours,
windows not strictly increasing, or a spacing outside 1..window.

`planRotation(in)` with `in.policy.tiers` non-empty:
1. Scheduled backups with readable manifests, newest first. The newest is always kept.
2. For each other backup: age = max(0, now - createdAt). Tier = first tier with age < window hours. No tier: candidate.
   In a tier: bucket = floor(createdAt / spacing) (UTC ms from the epoch); the newest backup of a (tier, bucket) pair
   stays, the others are candidates.
3. Candidates, oldest first, go through the existing removal guard: removed only when every version id is live or in a
   backup that stays; otherwise kept and counted once in `keptUnique`.
4. The quota step as before.
Without tiers: exactly the MG-348 plan. Manual, named and unreadable backups are never removed.
