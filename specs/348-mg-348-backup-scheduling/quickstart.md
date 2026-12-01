# Quickstart: MG-348 Backup scheduling

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "backup_schedule|studio_backup" -j 16
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "backup_schedule"
```

Expected: `workspace_backup_schedule_check: OK` (simulated clock; one backup per day, rotation, unique history kept,
sticky failure, over-quota visible) and `test_studio_backup` passing. See [contracts/backup-schedule.md](contracts/backup-schedule.md).
