# Quickstart: MG-376 Session integration gate

```powershell
cmake --build --preset windows-msvc-release -j 16 --target session_gate_core_check test_session_gate_sqlite
ctest --preset windows-msvc-release -R "session_gate" -j 16
cmake --build --preset windows-msvc-core-debug -j 16 --target session_gate_core_check
ctest --preset windows-msvc-core-debug -R "session_gate" -j 16
```

Expected: `session_gate_check: OK` (memory store) and `test_session_gate_sqlite` passing (real file) for the guided,
collaborative and autonomous modes. No provider is constructed.
