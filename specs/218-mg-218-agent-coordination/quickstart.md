# Quickstart: MG-218 Agent coordination

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "orch|test_orch_coordination"
cmake --preset windows-msvc-core; cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "orch|core"
```

Expected: `test_orch_coordination` passes (role contracts, session order, determinism, conflicts, refresh, budgets,
cancellation, log bounds); `core.orchestration_standalone` prints `orchestration_check: OK` including the coordinator
step. Contract: [contracts/coordinator-api.md](contracts/coordinator-api.md).
