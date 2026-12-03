# MG-347 Backup creation: research notes

Round 3 research note (one file per feature). New sources S700 and S701 are registered in docs/lab/engineering/research/sources.json
and docs/lab/engineering/research/source-register.md (read live on 2026-12-01, read-only page fetches). Claims are paraphrased. Nothing
was downloaded or committed. Existing sources reused: S360/S361 (WAL, synchronous FULL), S363 (online backup API),
S368 (how to corrupt: never copy a live database with its journal).

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S700 | SQLite "VACUUM" | 2.1 VACUUM with an INTO clause; 3 How VACUUM works | Writes a consistent snapshot into a new (non-existent or empty) file, original unchanged; flushed after writing under synchronous NORMAL/FULL; an interrupted run may leave an incomplete output. | An engine-written snapshot includes every committed transaction, also those still in the write-ahead journal, without copying the live file. | Copy the file with -wal/-shm (S368: inconsistent); C backup API (not reachable, ADR 0001 decision B); row export. | `test_workspace_backup` |
| S701 | Microsoft "MoveFileExW" | lpNewFileName; dwFlags table | Directories move only within a drive; an existing destination fails without replace, and replace refuses an existing directory. | One same-volume rename of a verified staging folder publishes a backup completely or not at all, never over an existing one. | Write in place; copy staged files into place. | `core.workspace_backup_standalone` |

## Design summary

`mg::ws::createBackup` (Qt-free) stages `<root>/.staging-<name>/`, asks the store for a snapshot file
(`WorkspaceStore::snapshotInto`; SQLite: `VACUUM INTO`, then on a separate connection to the copy only: scrub the
export-excluded transcript tables, switch to the rollback journal, compact), hashes it, opens it read-only through the
caller's opener, runs the store's integrity report, recomputes the snapshot summary from the copy, checks the workspace
identity against the live store, writes `manifest.json` (`mg.backup/1`), re-hashes the copy (verification must not
change it) and renames the staging folder to `<root>/<yyyymmddThhmmssmmmZ>-<8 hex>/`. Any failure removes the staging
folder. `verifyBackupFolder` repeats every check on a published folder; `listBackups` lists published folders and reports
unreadable manifests.

## Observed result (this host, 2026-12-01)

See .autonomy/evidence/MG-347/ for raw logs: 106 versions (the last five only in the write-ahead journal while a second
reader held an older snapshot) were backed up and verified in 36 ms; the manifest equalled the recomputed one; the copy opened
in a new folder had every live version with the same content hash and the same head; transcript rows were scrubbed by
default and kept on request; a byte-flipped copy and a tampered manifest were rejected; a backup was refused while a
write transaction was open; the live workspace was not written.

## Limits

The snapshot is taken on the store's own thread and holds one read snapshot for its duration. No power-cut, removable
media or network-share result is claimed. Backups are not encrypted; scheduling, quota and status are MG-348; restore as
a new workspace with checks before opening is MG-349.
