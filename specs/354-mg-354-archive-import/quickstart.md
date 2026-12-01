# Quickstart: MG-354 Archive import

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "archive_import|test_studio_backup" -j 16
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "archive_import"
```

Expected: `workspace_archive_import_check: OK` (every hostile case refused, nothing created) and
`test_workspace_archive_import` / `test_studio_backup` passing (round trip equal, sources unchanged).
