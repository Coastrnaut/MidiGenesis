# Research: MG-4218

## R1. Which identity survives saves but not copies?

- Decision: the folder's full path together with the identity (volume and file number) of `workspace.sqlite`.
- Rationale: every writer of the song database writes into the file (SQLite pages, the write-ahead journal and its
  checkpoint, in-place `VACUUM`); no product code replaces it (checked: `rename` and `replaceFile` callers in
  src/workspace, src/workspace_qt, src/cli_ws and src/gui touch backups, archives, album folders, the consent store and
  staging folders, never a live `workspace.sqlite`). A folder copy, `restore`, archive import and an unpack into the
  old folder all create a new file, so a new file number. A move keeps the file number and changes the path.
- Alternatives: the path alone (a backup restored into the original folder would keep the consent, C5); the file alone
  (a move would keep the consent silently, AC-3); a token written into the song (copied with it, the bug itself).

## R2. Where do copies come from? (spec inventory)

- backup (`createBackup`) snapshots the live database with the same workspace id and the view preferences, so the
  consent anchor travels; `restoreCopyAsNewWorkspace` keeps both. Archive export/import builds on the same snapshot.
- The mgproj export is a legacy single-file format without the view preferences, so no anchor and no consent (C7:
  nothing to change; covered by the same rule anyway).
- The studio window has no song grants; its archive import and backup restore use the same functions (C3, C4).

## R3. Old consents (AC-5)

- Decision: a grant without a place covers, and the first command that may write ties it to the current place.
- Limitation: a copy made before this change and used first keeps the consent instead of the original. Stated on the
  page; no way to tell the two apart afterwards.

## R4. Paths in the store

- Decision: SHA-256 of the comparable path text and of the identity text, hex. The store's "no personal paths" rule
  (MG-896 contract) holds.
