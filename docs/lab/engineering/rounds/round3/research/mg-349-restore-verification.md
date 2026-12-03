# MG-349 Restore verification: research notes

Round 3 research note (one file per feature). New sources S704 and S705 are registered in docs/lab/engineering/research/sources.json
and docs/lab/engineering/research/source-register.md (read live on 2026-12-01, read-only page fetches). Claims are paraphrased. Nothing
was downloaded or committed. Builds on MG-347 (S700, S701) and existing S368 (how to corrupt).

| ID | Source | Exact section | Paraphrase | Design hypothesis | Alternatives | Test |
|---|---|---|---|---|---|---|
| S704 | SQLite "Database File Format" | 1.3 The Database Header (1.3.1, 1.3.14, 1.3.15) | The header holds the magic string, page size, change counter, user version and application id. | Checking identity and schema before opening, with the adapter's application-id and newer-schema refusal, keeps foreign or newer files out. | Let queries fail after copying. | `core.workspace_restore_standalone`, `test_workspace_restore` |
| S705 | git-fsck documentation | DESCRIPTION; OPTIONS (--connectivity-only); DISCUSSION | Verifies hashes and that referenced objects exist; connectivity-only checks cannot see blob corruption; fsck cannot repair, it points to backups. | Reading every version with all the content it refers to proves completeness that per-blob hashes cannot. | Integrity check only; sampling. | `test_workspace_restore` (score content removed, manifest rewritten: refused) |

## Design summary

`mg::ws::verifyBackupForRestore` refuses a manifest whose schema version is outside 1..kSchemaVersion, runs the MG-347
folder verification (exact files, SHA-256 and size, integrity check, foreign keys, blob re-hash, summary recomputed
from the copy) and decodes every stored version through the workspace service (envelope plus every referenced blob,
hash-verified). `restoreBackupAsNewWorkspace` refuses an existing target, verifies, copies the file into a staging
folder next to the target under the workspace database name, re-hashes it, opens it writable there (normal migrations),
records a `workspace.restored` event with the backup id and its creation time, re-runs the integrity report and renames
the staging folder to the target. The backup and the original workspace are never opened writable; any failure leaves
neither the target nor the staging folder. The studio adds File > Restore Backup as New Workspace....

## Observed result (this host, 2026-12-01)

See .autonomy/evidence/MG-349/: a 31-version workspace restored into a new folder with identical versions and head while the original and the backup stayed byte-identical; flipped bytes, truncation, an altered manifest, removed content with a matching manifest and a newer schema were all refused with no folder left; damaged version content that passes the engine checks was refused by the version decode (core check).

## Limits

Corruption cases are injected by the test (flipped bytes, truncation, altered manifest, removed content with a matching
manifest, newer schema); no failing medium is used. The restored workspace keeps the backup's workspace identity.
