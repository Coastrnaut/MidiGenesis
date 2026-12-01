# Quickstart: MG-474 Task conflict view

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core.task_conflicts|test_task_conflict_panel" -j 16
cmake --build --preset windows-msvc-core-release -j 16
ctest --preset windows-msvc-core-release -R core.task_conflicts
```

Expected: `task_conflicts_check: OK`. See [contracts/task-conflicts.md](contracts/task-conflicts.md).
