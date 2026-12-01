# Quickstart: MG-330 Composer session bridge

```powershell
cmake --build --preset windows-msvc-release
ctest --preset windows-msvc-release -R "workspace_session_record|test_session_workspace|test_composer_session|test_document_workspace|test_studio|test_provider_entrypoints"
cmake --build --preset windows-msvc-core-debug
ctest --test-dir build/windows-msvc-core -C Debug -R "workspace_session_record|orch"
```

Expected: record check OK; `test_session_workspace` passes (panel recreation keeps the session; reopen restores without
asking for a provider; restored approval hash-exact; stale refused); existing session tests unchanged.
