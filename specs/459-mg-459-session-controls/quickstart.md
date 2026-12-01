# Quickstart: MG-459 Session controls

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core\.session_controls|test_session_controls_bar" -j 16
cmake --build --preset windows-msvc-core-release -j 16
ctest --preset windows-msvc-core-release -R "core\.session_controls"
```

Expected: `session_controls_check: OK` (guided lifecycle, save/close/reopen with a dispatch intent -> uncertain, crash
reopen with and without running tasks, explicit resume, read-only, collaborative and autonomous start);
`test_session_controls_bar` passes (reasons on disabled buttons, declined cancel, close checkpoint, reopen in a new
SQLite store instance with the request census unchanged, Resume re-opens the gate).
