# Contract: backup manifest limits, read-back and the scheduler's wait (MG-4084)

## Writing a backup (`createBackup`)

- A manifest with its history description larger than `request.manifestLimit` (default 64 MiB) is written without it;
  `BackupInfo::historyLeftOut` is true. Text shown: `history description left out: too large`.
- Too large even without it: `ws.backup.manifest`, message "the backup manifest is too large even without the history
  description". When the estimate from the live song already shows it, no folder is created; when only the copy shows
  it, the staging folder is removed.
- The manifest is read back from the staging folder with `readBackupManifest(staging, manifestLimit)`; a refused read or
  a different manifest fails the backup (`ws.backup.manifest`, or the reader's own code) and removes the staging folder.
- Any failure, also an injected `faultForTest` error at "copied", "manifest" or "written", removes the staging folder; nothing is
  published. A process ended during the copy leaves only `.staging-<name>`, which `listBackups` never lists.

## Reading a backup folder

- `readBackupManifest(directory, limit = kMaxFolderManifestBytes)` (256 MiB): file size and JSON limits together.
  Errors: `ws.backup.missing`, `ws.backup.manifest` ("the backup manifest is too large", "... is not a JSON object", ...),
  `ws.backup.io`.
- Used by `listBackups`, `verifyBackupFolder`, `verifyBackupForRestore` and the read-back. All other checks unchanged.
- The portable archive's `backup/manifest.json` entry keeps the 64 MiB cap (`ws.archive.limit`).

## Scheduler

- After a failed scheduled tick at T, ticks before T + 1 h return "not due"; `status().nextDue` >= T + 1 h.
- An unreadable folder named `yyyymmddThhmmssmmmZ-xxxxxxxx` with time T, newer than the newest readable scheduled backup,
  holds the next due time to T + 1 h at the earliest.
- A date later than the tick's time holds nothing, in a folder name or in a readable manifest; the clean-up ranks such
  backups after all others. A failed attempt's wait that ends more than 1 h after the tick's time is dropped.
- The space rule removes a readable scheduled backup only when the readable backups' bytes are over the limit;
  unreadable folders are never removed.
- Status sentence: "N unreadable backup folder(s) (S MB) are kept untouched." and, after a backup without history,
  "Last backup <time> (history description left out: too large)."

## CLI (`ws backup`)

- Text: an extra line `history description left out: too large` after "left out: ..." when it happened.
- JSON: `"historyLeftOut": true|false`.

## Tests (`backlog.mg4084.<case>`, program `mg4084_backup_manifest`)

| Case | Checks | Plant (red) |
|------|--------|-------------|
| ac01 | 20 kB limit, 100 versions: written without history, says so, listed, verified, restored; 2 kB limit: refused `ws.backup.manifest`, 0 folders | no size check |
| ac01b | read-back runs: a manifest changed at the "written" step (one byte of its label made a control character) is refused, 0 folders | no read-back |
| ac01c_clock | failing opener + unreadable folder: 10 ticks 1 min apart, at most 1 attempt | today's due time |
| ac01c_ahead | damaged folder, readable scheduled backup and failed attempt, each dated a year ahead: 1 backup at the next tick, 0 in the 10 after it, kept with keep = 1 | dates ahead count as recent |
| ac01c_space | 2 readable + 1 large unreadable over the limit: both readable stay; status names the size | today's sum |
| ac02 | 70 MiB padded manifest: listed, verified, restore-checked | only the file limit raised |
| staging_kill | child ended at "copied": only `.staging-` left, not listed | listing dot folders |
| disk_full | injected `ws.store.disk_full` at "copied": refused, 0 folders | staging not removed |
