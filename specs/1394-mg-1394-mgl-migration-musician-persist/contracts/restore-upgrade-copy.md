# Contract: restore a safety copy (MG-1394)

`restoreCopyAsNewWorkspace(copyDirectory, targetDirectory, databaseFileName, open, now, observer)`
- manifest schema `mg.migration-backup/1`: verify folder (two parts, size, SHA-256), file version 1..current, integrity
  and foreign keys, every version decoded; then the MG-349 staging, re-hash, open, event, integrity check, rename.
- any other manifest: `restoreBackupAsNewWorkspace` unchanged.
- errors: `ws.migration.*`, `ws.restore.*`, `ws.backup.*`, `ws.store.*`; no paths in messages. A target equal to or inside
  the copy's folder is `ws.restore.target`.

`listMigrationCopies(songFolder)`: `<songFolder>/migration-backups/*`, staging folders left out; missing folder = empty.

Studio, File > Restore Backup as New Workspace: when the open song has safety copies, a list asks "Restore from:" with
"A backup folder that I choose" first, then "Copy from before the upgrade of <date> (file version N)", newest first,
damaged ones with " - damaged". Then the new folder is asked for.

Backup Status, when copies exist, ends with: "N copy/copies from before a file upgrade kept (newest <date>); File >
Restore Backup as New Workspace restores one."

`midigenesis_ws restore <safety copy folder> --into <new folder>` works as for a backup.
