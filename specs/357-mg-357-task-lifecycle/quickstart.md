# Quickstart: MG-357 Task lifecycle

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "test_task_lifecycle|core.orchestration_tasks" -j 16
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R core.orchestration_tasks
```

Expected results:

- The 81-pair matrix accepts exactly the 23 table pairs.
- The system and agent actors are refused all 7 user-only moves.
- The restart rule changes only running tasks.
- The core check prints `orchestration_tasks_check: OK`.

The contract is [contracts/task-lifecycle.md](contracts/task-lifecycle.md).
