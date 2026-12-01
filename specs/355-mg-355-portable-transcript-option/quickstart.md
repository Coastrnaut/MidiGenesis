# Quickstart: MG-355 Portable transcript option

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "portable_transcripts|workspace_archive" -j 16
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "workspace_archive"
```

Expected: `test_workspace_portable_transcripts`, `test_workspace_archive` and `core.workspace_archive_standalone` pass.
