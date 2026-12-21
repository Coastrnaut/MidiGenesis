# Research: Restore the copy made before a file upgrade (MG-1394)

- **What exists**: `migrationBackup()` and `verifyMigrationBackupFolder` (MG-352) are used only by tests; no studio,
  command-line or core path restores such a folder. `restoreBackupAsNewWorkspace` refuses it with `ws.backup.manifest`.
- **Decision**: share the second half of the MG-349 restore. **Rationale**: staging, re-hash, event, integrity check and
  rename are the parts that protect the files; a second implementation could differ. **Alternative**: rewrite the safety
  copy as an ordinary backup first: rejected, it needs a write next to the only good copy.
- **Decision**: one function chooses by manifest schema. The archive import keeps calling the MG-349 function, so an
  archive can never carry a safety copy.
- **Decision**: an old file made by an older build is the test input. The committed cross-version archive (MG-676) holds
  one at file version 10; opening it writable makes a real upgrade and a real safety copy. **Alternative**: tables built
  by hand at version 10 (as in MG-352's tests): they hold no real versions, so notes could not be compared.
- **Decision**: the list opens before the folder dialog only when the open song has safety copies, so nothing changes for
  other songs.
