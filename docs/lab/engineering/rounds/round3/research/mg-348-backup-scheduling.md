# MG-348 Backup scheduling: research notes

Round 3 research note (one file per feature). New sources S702 and S703 are registered in docs/lab/engineering/research/sources.json
and docs/lab/engineering/research/source-register.md (read live on 2026-12-01, read-only page fetches). Claims are paraphrased. Nothing
was downloaded or committed.

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S702 | restic "Removing backup snapshots" | forget vs prune; removing snapshots according to a policy | Retention policies choose which snapshots to keep (keep options are ORed); data is deleted only when no remaining snapshot references it; dry runs and checks are advised. | Separating "which backups to keep" from "which history may disappear" stops rotation from deleting unique history. | Calendar tiers; age-only deletion. | `core.workspace_backup_schedule_standalone` (independent no-version-lost oracle) |
| S703 | Apple "Back up your Mac with Time Machine" | Learn about backup frequency and duration | Hourly backups for a day, daily for a month, weekly after; the oldest backups are deleted when the disk is full. | People expect daily automatic backups; deleting the oldest when full is replaced here by a visible over-quota status when they hold unique history. | Delete oldest when full (rejected: section 5). | `core.workspace_backup_schedule_standalone`, `test_studio_backup` |

## Design summary

`mg::ws::BackupScheduler` (Qt-free, clock passed in) creates a scheduled MG-347 backup when the interval (default 24 h)
has passed since the newest scheduled backup, manual and named backups on request, and rotates scheduled backups after
each success with `planRotation`: beyond the keep count (default 7) or over the quota (default 1 GiB), oldest first,
never the newest scheduled one, and only when every version id the backup lists is in the live song or in a backup that
stays. Manual, named and unreadable backups are never removed. The status keeps the last success, a sticky last failure
(cleared only by a later success), the next due time, counts, bytes and the last rotation. The studio ticks it at song
open and every 60 seconds and offers File > Back Up Now, Create Named Backup... and Backup Status..., with a status-bar
indicator whose accessible name carries the full status sentence. Policy is per user (application settings keys
`backup/enabled`, `backup/intervalHours`, `backup/keep`, `backup/quotaMiB`, `backup/root`).

## Observed result (this host, 2026-12-01)

See .autonomy/evidence/MG-348/ (simulated clock in the core check; real files in the studio test).

## Limits

The multi-day schedule is shown with a simulated clock, not by leaving the studio open for days. The live history is
append-only today, so the unique-history protection is demonstrated with a backup whose manifest lists a version the
song no longer has. No background service runs backups while the studio is closed.
