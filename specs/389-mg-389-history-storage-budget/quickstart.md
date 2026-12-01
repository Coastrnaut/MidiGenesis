# Quickstart: MG-389 History storage budget

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -j 16 -R "storage_budget|test_studio_storage|candidate_promotion|history_search|workspace|^ux\.|^docs\.|^governance\.|arch"
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -j 16 -R "storage_budget|workspace"
```

Expected: `workspace_storage_budget_check: OK` - shared bytes and growth match the oracle; thresholds exact; budget
survives re-open; each reference kind makes a candidate ineligible with its reason; a confirmed cleanup frees exactly the
previewed bytes and nothing else changes; stale codes and ineligible selections remove nothing. `test_studio_storage`
passes on a real SQLite workspace (foreign keys and integrity report clean after cleanup, reopen).
Contract: [contracts/storage-budget.md](contracts/storage-budget.md).
