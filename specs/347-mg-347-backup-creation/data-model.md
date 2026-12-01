# Data model: MG-347 Backup creation

No database migration. Files only.

## Backup folder

`<root>/<name>/` where `<name>` = `<yyyymmddThhmmssmmmZ>-<8 lowercase hex>` (UTC creation time, random suffix).
Contents, exactly: `backup.sqlite` (the verified snapshot) and `manifest.json`. While being written the folder is
`<root>/.staging-<name>/`; it is renamed only after verification. Default root: `<workspace>/backups/`.

## SnapshotSummary (computed from any store reader)

| Field | Meaning |
|---|---|
| workspaceId | workspace identity (uuid) |
| schemaVersion | schema version of the copy (1..kSchemaVersion) |
| branches | sorted by name: name, id, head revision id (empty when none) |
| revisions | every version id, in sequence order |
| blobCount, blobDigest | number of blobs; SHA-256 hex over the sorted blob hashes joined by "\n" |
| counts | events, candidates, proposals, decisions, sessions, tasks |

## BackupManifest (`mg.backup/1`, canonical JSON, sorted keys)

`schema`, `backupId` (= folder name), `createdAt` (UTC text), `reason` (manual | scheduled | named), `label` (0..120
bytes, no control characters), `file` (`backup.sqlite`), `fileSha256`, `fileBytes`, `excluded` (table names scrubbed
from the copy), `snapshot` (SnapshotSummary as above).

Validation: unknown schema → `ws.backup.manifest`; a manifest that differs from the one recomputed from its copy →
`ws.backup.mismatch`.

## SnapshotInventory (storage port)

`schemaVersion`, `revisions` (ids, sequence order), `blobHashes` (sorted), `events`, `candidates`, `proposals`,
`decisions`, `sessions`, `tasks`.
