# Quickstart: MG-588 validation

Offline; no provider request.

```powershell
cmake --build --preset windows-msvc-release -j 6
ctest --preset windows-msvc-release -j 6 -R "^(core\.model_parameters|test_provider_parameters|test_provider_parameters_panel|core\.claude_connect|test_claude_connect|test_connect_claude_dialog|test_provider_settings|test_claude_messages|test_provider_profiles_store)$"
cmake --build --preset windows-msvc-core-release -j 6
ctest --preset windows-msvc-core-release -j 6 -R "^core\.(model_parameters|claude_connect)$"
```

Expected: all pass. `test_provider_parameters` shows that a mock connect writes the derived values into the provider
settings with no manual entry. `test_provider_parameters_panel` shows nine rows with sources, plus overrides, invalid
input and reset. Logs: `.autonomy/evidence/MG-588/`.
