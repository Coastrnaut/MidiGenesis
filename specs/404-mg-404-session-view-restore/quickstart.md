# Quickstart: MG-404

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core.shell_view_session|test_session_view_restore|workspace|test_document_workspace|shell" -j 16
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R core.shell_view_session
```

Expected: `shell_view_session_check: OK (...)`; the Qt suite passes. See the [contract](contracts/view-session-contract.md).
