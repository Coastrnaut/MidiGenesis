# Quickstart: MG-478 Task queue controls

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core.queue_controls|test_queue_controls_panel"
cmake --build --preset windows-msvc-core-release -j 16
ctest --preset windows-msvc-core-release -R core.queue_controls
```

Expected: `queue_controls_check: OK` with the skip-oracle comparison and the 512-task timing printed. See
[contracts/queue-controls.md](contracts/queue-controls.md) and [data-model.md](data-model.md).
