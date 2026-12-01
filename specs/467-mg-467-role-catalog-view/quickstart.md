# Quickstart: MG-467 Role catalog view

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "agentviz_role_catalog|test_role_catalog_panel" -j 16
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-release -j 16
ctest --preset windows-msvc-core-release -R agentviz_role_catalog
```

Expected: `agentviz_role_catalog_check: OK` (20 roles, capability oracle, four-status fixture, composer mapping,
failed source, zero writes) and `test_role_catalog_panel` passes (legacy note, attached SQLite session statuses,
source switching, keyboard, naming, no writes). See [contract](contracts/role-catalog.md).
