# Quickstart: MG-360 Task assignment

## Run the tests

Release build and tests:

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "test_task_assignment|test_session_service|test_session_sqlite|core.orchestration_tasks" -j 16
```

Qt-free core build and check:

```powershell
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R core.orchestration_tasks
```

## Expected results

- New sessions have assignment version 1 for every task.
- After the reassignments, the branch heads and the revision count are unchanged.
- Every invalid case is refused with its typed error.
- The assignment history is the same after the SQLite workspace is reopened.

The full interface is in the [task assignment contract](contracts/task-assignment.md).
