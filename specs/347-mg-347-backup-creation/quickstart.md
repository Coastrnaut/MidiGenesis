# Quickstart: MG-347 Backup creation

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "workspace_backup" -j 16
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "workspace_backup"
```

Expected: `core.workspace_backup_standalone` prints `workspace_backup_check: OK`; `test_workspace_backup` passes
(active write-ahead journal, manifest equals recomputed, restored copy equals live versions, transcripts scrubbed,
corrupt copy rejected, nothing overwritten). See [contracts/backup.md](contracts/backup.md).
