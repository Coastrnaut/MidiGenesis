# Quickstart: MG-461 Provider handoff UI

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core\.provider_handoff|test_provider_handoff_dialog" -j 16
cmake --build --preset windows-msvc-core-release -j 16
ctest --preset windows-msvc-core-release -R "core\.provider_handoff"
```

Expected: `provider_handoff_check: OK` (preview and apply; budget, unknown requests and offline roles);
`test_provider_handoff_dialog` passes (consent declined changes nothing, accepted moves only the unfinished task,
reopen keeps it, offline needs no consent, read-only disables Hand off, names and tab order). No real provider is
contacted; profiles are opaque test ids.
