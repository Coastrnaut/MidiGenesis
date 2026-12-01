# Quickstart: MG-479 Per-role configuration

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core.role_configuration|test_role_config_panel"
cmake --build --preset windows-msvc-core-release -j 16
ctest --preset windows-msvc-core-release -R core.role_configuration
```

Expected: `role_configuration_check: OK`. See [contracts/role-configuration.md](contracts/role-configuration.md) and
[data-model.md](data-model.md).
