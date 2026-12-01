# Data model: MG-348 Backup scheduling

No migration; nothing stored in the song.

## BackupPolicy (per user, QSettings `backup/enabled`, `backup/intervalHours`, `backup/keep`, `backup/quotaMiB`, `backup/root`)

| Field | Default | Range |
|---|---|---|
| enabled | true | |
| intervalHours | 24 | 1..168 |
| keepScheduled | 7 | 1..365 |
| quotaBytes | 1 GiB | 16 MiB..1 TiB |
| root | `<workspace>/backups` | a folder |

## Rotation input / output

Input: listed backups (directory, manifest or problem), folder sizes, live version ids, policy. Output: directories
to remove (oldest first), keptUnique (scheduled backups that would be removed but hold a version id found nowhere
else), bytesAfter, overQuota (bytesAfter > quota).

Rules: candidates = readable manifests with reason `scheduled`, newest first; the first `keep` are kept; the rest, and
then (while over quota) the oldest kept ones beyond the newest one, are removed when all their version ids are in
(live ∪ version ids of every backup that stays). Never a candidate: manual, named, unreadable, the newest scheduled.

## BackupStatus

lastSuccessAt, lastSuccessId, lastFailureAt, lastFailure (code, message), nextDue, backups, invalid, bytesUsed,
quotaBytes, overQuota, prunedLastRun, keptUnique.
