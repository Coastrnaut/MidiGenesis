# Quickstart: MG-564

```powershell
cmake --build --preset windows-msvc-release -j 16 --target test_fault_corruption
ctest --preset windows-msvc-release -R "test_fault_corruption|workspace_restore|workspace_backup|archive_import|health" -j 16
```

Expected: pass; each slot prints an `MG-564` line with the counts of damaged copies and verdicts (silent 0), seeds and
journal landing versions. See [contract](contracts/corruption-verdict.md).
