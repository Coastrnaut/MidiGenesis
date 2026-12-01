# Quickstart: MG-358 Task DAG

Build and test with the full preset:

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "test_task_dag|core.orchestration_tasks" -j 16
```

Build and test with the Qt-free core preset:

```powershell
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R core.orchestration_tasks
```

Expected results:

- Every edge that would close a cycle is refused, and the error names the path.
- The 3-section plan has 16 tasks.
- With form, harmony and motif succeeded, the ready set is exactly bass and rhythm of every section.
- Independence matches a brute-force reachability oracle.

See [contracts/task-dag.md](contracts/task-dag.md).
