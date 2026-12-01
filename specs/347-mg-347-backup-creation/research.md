# Research: MG-347 Backup creation

Sources (registered as S700, S701; read-only page fetches on 2026-12-01; paraphrased):

- **S700 SQLite "VACUUM" (section 2.1 VACUUM with an INTO clause; section 3 How VACUUM works)**: the target must not
  exist or be empty; the original is unchanged; the output is a consistent snapshot of the original; with synchronous
  NORMAL or FULL the output is flushed after writing; an interrupted run can leave an incomplete output; compared with
  the backup API it yields a minimal copy and purges deleted content.
- **S701 Microsoft "MoveFileExW" (lpNewFileName; dwFlags table)**: a directory can be moved only on the same drive; when
  the destination exists the move fails unless replace is requested, and replace refuses an existing directory.

Existing: S363 (online backup API), S368 (how to corrupt: never copy a live database file with its journal), S360/S361
(WAL, synchronous FULL).

## Decisions

- **Decision**: snapshot with `VACUUM INTO` into a staging directory on the backup root's volume.
  **Rationale**: the only consistent-snapshot mechanism reachable through the Qt SQL driver (ADR decision B); reads
  committed WAL content; never touches the live file (S700, S368).
  **Alternatives**: copy `workspace.sqlite` (+wal/shm) - rejected (S368: inconsistent, may lose WAL content); the C
  backup API - not reachable (S363 needs the C interface); exporting rows through the store port - rejected (a second
  serialization to keep in sync with every migration).
- **Decision**: verify before publishing (integrity_check, foreign_key_check, blob re-hash, identity, summary).
  **Rationale**: S700 notes an interrupted snapshot can be incomplete; a backup must be proven readable before it is
  listed.
- **Decision**: publish by renaming the complete staging directory; the final name is fresh and must not exist.
  **Rationale**: S701: a directory rename on one volume either happens or not, and never replaces an existing
  directory - no half-published backup and no overwrite. Staging lives inside the root, so it is the same volume.
- **Decision**: scrub `provider_transcripts` and `transcript_settings` (MG-492 `workspaceExportExclusions`) from the
  copy only, then compact the copy, before verification and hashing. **Rationale**: section 5 "excludes keys and raw
  transcripts by default"; ciphertext is Windows-account-bound anyway. **Alternative**: keep them (opt-in flag
  `includeTranscripts`, default false).
- **Decision**: the manifest is computed from the copy, not from the live store. **Rationale**: "manifest matches
  snapshot" by construction; a live write between snapshot and summary cannot make them disagree.
- **Decision**: the copy is switched to rollback journal mode before verification. **Rationale**: a read-only open of a
  WAL-mode file creates `-wal`/`-shm` side files; the backup folder must contain exactly two files.
