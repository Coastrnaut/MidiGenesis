# Quickstart: MG-383 Version diff

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "workspace_version_diff" -j 16
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "workspace_version_diff" -j 16
```

Expected: `core.workspace_version_diff_standalone` prints `workspace_version_diff_check: OK` (fixtures, 500-sequence
oracle, determinism, resolution by id/branch/name, unknown refused, nothing written, 100k-note timing reported).
