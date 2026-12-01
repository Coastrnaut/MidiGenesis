# Quickstart: MG-380 Named versions

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -j 16 -R "named_versions|test_workspace_versions|workspace_service"
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -j 16 -R named_versions
```

Expected: `workspace_named_versions_check: OK` - the active list equals the oracle after every step and after
reopening; names resolve to exactly the recorded content; reuse, invalid, unauthorized and read-only attempts are
refused; corrupted named content is reported. `test_workspace_versions` namesAfterReopen passes on a SQLite file.
Contract: [contracts/named-versions.md](contracts/named-versions.md).
