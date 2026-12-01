# Quickstart: MG-356 Persistence end-to-end

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "persistence_e2e" -j 16
```

Expected: `test_workspace_persistence_e2e` passes all stage slots and the sensitivity check.
