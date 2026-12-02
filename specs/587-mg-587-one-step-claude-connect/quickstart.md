# Quickstart: MG-587 validation

All checks are offline; no real Claude request (the real connect is MG-606, owner-capped).

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 6
ctest --preset windows-msvc-release -j 6 -R "^(core\.claude_connect|test_claude_connect|test_connect_claude_dialog|test_credentials|test_provider_settings|test_claude_messages)$"
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-release -j 6
ctest --preset windows-msvc-core-release -j 6 -R "^core\.claude_connect$"
```

Expected: every test passes; `test_claude_connect` labels every scripted path as mock and the security scan reports
zero key occurrences in captured logs, the settings file, the consent file and the temporary workspace.
Logs: `.autonomy/evidence/MG-587/`.
