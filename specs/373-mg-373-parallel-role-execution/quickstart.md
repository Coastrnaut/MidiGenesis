# Quickstart: MG-373 Parallel role execution

```powershell
cmake --build --preset windows-msvc-release -j 16 --target parallel_roles_core_check
ctest --preset windows-msvc-release -R "parallel_roles" -j 16
cmake --build --preset windows-msvc-core-debug -j 16 --target parallel_roles_core_check
ctest --preset windows-msvc-core-debug -R "parallel_roles" -j 16
```

Expected: `parallel_roles_check: OK`. Scenarios (mock providers only): determinism over 1/2/8 workers with random
delays; conflict matrix; dependent/duplicate refusal; shared call/token/time limits with four workers; tool-loop turns
charged; durable MG-485 ledger limit under concurrent workers; main unchanged.
