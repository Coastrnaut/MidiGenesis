# Quickstart: MG-548 Memory budgets

```powershell
cmake --preset windows-msvc; cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -j 16 -R "core.memory_budget|test_memory_budget|perf.memory_budget"
build\windows-msvc\Release\memory_budget_bench.exe --out .autonomy\evidence\MG-548\memory.json
python -I scripts\memory_budget_check.py .autonomy\evidence\MG-548\memory.json --record
cmake --preset windows-msvc-core; cmake --build --preset windows-msvc-core-debug -j 16; ctest --preset windows-msvc-core-debug -R core.memory_budget
```
