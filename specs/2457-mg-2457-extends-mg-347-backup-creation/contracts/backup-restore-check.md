# Contract: backup-restore check program (`mg2457_backup_restore`)

Invocation: `mg_qt_tests mg2457_backup_restore <case>` where `<case>` is `ac03`, `ac04` or `ac05`. Exit code 0 and the
last line `mg2457_backup_restore <case>: OK ...` on success. On failure, exit code 1 and a `CHECK failed` line naming
the first difference.

- **ac03**:
  - Original: main with a song and edits, the alternative "Darker", a pending and a rejected suggestion.
  - Backup, then restore as a new workspace. VersionIdentity and SuggestionLinkage equal the original's.
  - Twin (one suggestion's content differs): VersionIdentity and HeadSet equal the original's, and SuggestionLinkage
    differs at that suggestion.
- **ac04**:
  - Original with two tracks, "Darker" and a named version. A named backup (reason named, label "before mix") is listed
    and verified.
  - After restore, HeadSet, NamedSet and TrackDigest equal the original's.
  - Twin (one note's velocity differs on main's last version): the counts are equal, and TrackDigest differs at that
    track.
- **ac05**:
  - An open write transaction makes createBackup fail with `ws.store.busy`, with 0 folders under the root.
  - After 3 main edits and 1 alternative edit, the backup made after each acknowledgement has the live HeadSet and holds
    every acknowledged version.
  - A flipped byte gives `ws.backup.hash` from verification, the restore is refused and no target exists.
  - An existing target gives `ws.restore.exists` and stays unchanged.
  - Deleting a backup leaves the live summary unchanged.

All cases: after each restore, the backup still verifies with the same file hash and the original's snapshot summary is
unchanged (FR-010).
