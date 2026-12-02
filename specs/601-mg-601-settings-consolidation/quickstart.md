# Quickstart: MG-601 Settings consolidation

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 6
ctest --preset windows-msvc-release -R "core.shell_settings|test_settings_window|test_ai_connection_wiring|governance.ia_catalogue" -j 6
cmake --build --preset windows-msvc-core-release -j 6
ctest --preset windows-msvc-core-release -R core.shell_settings
```

Expected: `shell_settings_check: OK`; `test_settings_window` passes (28/28 catalogue Settings items reachable, one
entry each). See [contracts/settings-window.md](contracts/settings-window.md).
