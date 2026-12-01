# Quickstart: MG-386 Revision restore

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "workspace_revision_restore|test_studio_restore|ux\.|edit_paths" -j 16
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "workspace_revision_restore" -j 16
```

Expected: `workspace_revision_restore_check: OK` and `test_studio_restore` passing (hash equality by id/name/branch,
history reachable and verified after reopen, refusals write nothing). See contracts/revision-restore.md.
