# Quickstart: MG-590 validation

```powershell
cmake --build --preset windows-msvc-release -j 6 --target connection_status_check test_connection_status_indicator test_provider_factory_outcome
ctest --preset windows-msvc-release -R "^(core\.connection_status|test_connection_status_indicator|test_provider_factory_outcome|test_provider_factory)$" -j 6
cmake --preset windows-msvc-core; cmake --build --preset windows-msvc-core-release -j 6 --target connection_status_check
ctest --preset windows-msvc-core-release -R "^core\.connection_status$"
```

Expected: all pass. No provider is contacted (scripted/mock adapters only). Manual check (owner, optional): in the
studio, the status bar shows "AI: offline"; after a failed AI request it shows the cause, "working offline" and Retry.
