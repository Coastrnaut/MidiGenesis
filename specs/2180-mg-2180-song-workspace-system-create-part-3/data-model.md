# Data model

- **BackupTier**: `windowHours` (1..87600), `spacingHours` (1..windowHours). Windows strictly increase across the list.
- **BackupPolicy.tiers**: 0..8 tiers; empty means the keep-count rule (MG-348).
- **RotationInput.now**: the planning time (UTC ms); required for tiers, ignored without them.
- **RotationPlan**: unchanged (`remove` oldest first, `keptUnique`, `bytesAfter`, `overQuota`).
