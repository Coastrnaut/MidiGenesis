# Data Model: MG-4084

## Limits (backup.h)

| Name | Value | Used by |
|------|-------|---------|
| `kMaxManifestBytes` | 64 MiB | the largest manifest a backup writes; the archive's `backup/manifest.json` entry cap |
| `kMaxFolderManifestBytes` | 256 MiB | reading a backup folder's manifest (list, verify, restore) |

`manifestFromJson(text, limit = kMaxFolderManifestBytes)`: refuses `text.size() > limit` and parses with
`maxBytes = max(limit, 64 MiB)`, `maxElements = 10,000,000 x ceil(limit / 64 MiB)`.

## BackupRequest (new fields, test only)

- `manifestLimit` (size, default `kMaxManifestBytes`): the write decision and the read-back limit.
- `faultForTest` (function of a step name returning an optional error): called at "copied" (the database copy is in the
  staging folder), "manifest" (before the manifest is written) and "written" (after the manifest is written, before
  its read-back; a test may change the file there). A returned error fails the backup at that step.

## BackupInfo

- `historyLeftOut` (bool): the manifest was written without `snapshot.history` because it was too large.

## BackupScheduler / BackupStatus

- `retryNotBefore_` (optional time): set to `now + 1 h` by a failed scheduled tick, cleared by any success.
- `BackupStatus::invalidBytes` (bytes of unreadable folders), `BackupStatus::lastHistoryLeftOut` (bool, for the last
  successful backup).
- Next due = latest of: newest readable scheduled + interval (or now), `retryNotBefore_`, and T + 1 h for each unreadable
  folder whose name parses as time T newer than the newest readable scheduled backup.

## State: a backup being made

1. Estimate without history from the live song → over the limit: refused, nothing created.
2. Staging folder `.staging-<name>` created, database copied ("copied" step), verified.
3. Manifest with history; over the limit → without history; still over → refused, staging removed.
4. "manifest" step; manifest written; read back with `readBackupManifest(staging, limit)`; not equal or unreadable →
   refused, staging removed.
5. Rename to `<name>`: published.
