# Quickstart: MG-352 Migration safety

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "workspace_migration" -j 16
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "workspace_migration_safety"
```

Expected: `core.workspace_migration_safety_standalone` prints `workspace_migration_safety_check: OK`;
`test_workspace_migration` passes all functions (upgrade with verified copy, injected failures at every statement,
process kill, newer schema unchanged, unusable root refused).
