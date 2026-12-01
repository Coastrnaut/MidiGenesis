# Quickstart: MG-353 Portable archive

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "workspace_archive|test_studio_backup" -j 16
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "workspace_archive"
```

Expected: `core.workspace_archive_standalone` prints `workspace_archive_check: OK`; `test_workspace_archive` and
`test_studio_backup` pass (export verified, no journal side files, no transcripts or key-shaped text, refusals leave
no files).
