# Research: MG-2457

## R1: How to make a planted suggestion change without writing a backup or the original

- **Decision**: build a twin workspace with the same fixed ids, times and versions. Only one suggestion's stored content
  bytes differ (they are stored as a separate content blob, so the version graph is the same). Back up and restore the
  twin, then compare it with the original.
- **Rationale**: the spec forbids writing the backup or the original. A twin shows that equal history and heads do not
  prove equal suggestions, which is exactly AC-3's point.
- **Alternatives considered**: editing the restored file with raw SQL was rejected, because it bypasses the store. Mutating
  an in-memory list was rejected, because it would not exercise the restore.

## R2: Track digest

- **Decision**: for each branch head, text lines of track id and name, then each note's id, start, length, pitch and
  velocity, in stored order.
- **Rationale**: readable on failure (the first differing line names the track), and exact.
- **Alternatives considered**: comparing the version content hash alone was rejected, because it does not name the track
  and AC-4 asks for track-level verification.

## R3: Busy refusal during an edit

- **Decision**: hold the live store's write transaction open, then call createBackup. Expect `ws.store.busy`. Then list
  the backup root and check that no published or `.staging-*` folder exists.
- **Rationale**: the SQLite store allows one transaction at a time. The backup reads the live file through the store, so
  the open edit is the concurrent edit.

## R4: Damaged backup

- **Decision**: flip one byte in the middle of the published `backup.sqlite`. verifyBackupFolder returns `ws.backup.hash`
  (the manifest records the file hash). restoreBackupAsNewWorkspace fails with a `ws.backup.*` error, and the target does
  not exist afterwards.

## R5: Existing target

- **Decision**: create the target folder with one marker file, restore into it, and expect `ws.restore.exists`. The
  marker file's bytes and the folder listing stay unchanged.
