# Quickstart: MG-346 Startup recovery

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "workspace_recovery|studio_recovery|studio_shutdown|studio_checkpoint|studio_autosave|session_sqlite|test_studio$" -j 16
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "workspace_recovery|workspace_shutdown"
```

Expected: `workspace_recovery_check: OK` (clean / interrupted / dirty classification, next task, scan writes nothing,
recover keeps score, drafts and proposals, nothing sent); `test_studio_recovery` passes on real temporary workspaces.
