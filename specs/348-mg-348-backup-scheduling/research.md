# Research: MG-348 Backup scheduling

Sources (S702, S703; read-only page fetches on 2026-12-01; paraphrased):

- **S702 restic "Removing backup snapshots"**: `forget` removes snapshot references by policy, `prune` removes data no
  remaining snapshot references; keep options (last n, hourly/daily/weekly..., within duration, tags) are ORed; the
  documentation advises a dry run first and a check afterwards.
- **S703 Apple "Back up your Mac with Time Machine"** (Learn about backup frequency and duration): hourly backups for 24
  hours, daily for a month, weekly for older; the oldest backups are deleted when the backup disk is full.

## Decisions

- **Decision**: keep-last-N for scheduled backups (default 7 at one per day) plus a byte quota; named and manual
  backups are never rotated. **Rationale**: S702's keep-last policy is simple and predictable; tiered thinning is
  unnecessary for local song backups. **Alternatives**: hourly/daily/weekly tiers (S703) - deferred.
- **Decision**: a backup is removed only when every version id it holds exists in the song or a kept backup (like
  S702's prune deleting only unreferenced data). **Rationale**: autocreator.md section 5 "no silent deletion of unique
  history". **Rejected**: S703's behavior of deleting the oldest backups when full - over-quota is shown instead.
- **Decision**: failures are sticky in the status until a later success. **Rationale**: section 5 "Save failures are
  sticky and actionable".
