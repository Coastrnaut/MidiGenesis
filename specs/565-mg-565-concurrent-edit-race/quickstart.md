# Quickstart: MG-565

```powershell
cmake --build --preset windows-msvc-release -j 16 --target test_fault_edit_race
ctest --preset windows-msvc-release -R "test_fault_edit_race|edit_sync|conflict_resolution|candidate_store|workspace_writer" -j 16
```

Expected: pass; two MG-565 lines (deterministic counts; randomized seeds 565000..565039 and counts). See
[contract](contracts/history-oracle.md).
