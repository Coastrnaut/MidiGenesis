# Quickstart: MG-591 validation

```powershell
cmake --build --preset windows-msvc-release -j 6 --target privacy_summary_check test_ai_account test_ai_settings_page test_ai_connection_wiring
ctest --preset windows-msvc-release -R "^(core\.privacy_summary|test_ai_account|test_ai_settings_page|test_ai_connection_wiring)$" -j 6
cmake --build --preset windows-msvc-core-release -j 6 --target privacy_summary_check
ctest --preset windows-msvc-core-release -R "^core\.privacy_summary$"
```

Expected: all pass. `test_ai_account` writes one fake key under a unique `MidiGenesis/test/mg591-<uuid>` target in the
Windows Credential Manager, deletes it and confirms it is gone (cleanup removes leftovers). No network, no LM Studio.
