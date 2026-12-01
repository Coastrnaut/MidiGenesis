# Quickstart: MG-349 Restore verification

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "workspace_restore|studio_backup" -j 16
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "workspace_restore"
```

Expected: `workspace_restore_check: OK`; `test_workspace_restore` passes (restored copy equals the original, every
corruption case refused with no folder left, original and backup unchanged). See [contracts/restore.md](contracts/restore.md).
