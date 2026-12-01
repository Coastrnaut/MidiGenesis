# Quickstart: MG-460 Task next action

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core\.next_action|test_next_action_card" -j 16
cmake --build --preset windows-msvc-core-release -j 16
ctest --preset windows-msvc-core-release -R "core\.next_action"
```

Expected: `next_action_check: OK` (guided steps follow the DAG with the readiness oracle; reopen and collaborative
milestones); `test_next_action_card` passes (headline per state, "Your step" in text, waiting reasons, no percentage).
