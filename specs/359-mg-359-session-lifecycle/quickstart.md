# Quickstart: MG-359 Session lifecycle

These commands build and test the feature on the full preset, then on the Qt-free core preset.

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "test_session_service|test_session_sqlite|core.orchestration_tasks|test_workspace_sqlite|test_workspace_writer|test_provider_budget_sqlite|test_provider_audit_sqlite" -j 16
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "core\."
```

Expected results:

- The SQLite suite creates a session, applies transitions and closes the file. It then reopens the file and reconstructs an identical session.
- After a simulated crash, recovery moves the running tasks to interrupted or uncertain.
- The mock provider records 0 calls.
- The existing workspace store suites still pass with the extended port.

The interface is documented in [contracts/session-service.md](contracts/session-service.md).
