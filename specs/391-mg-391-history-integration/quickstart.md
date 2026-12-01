# Quickstart: MG-391 History integration

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -j 16 -R "history_integration|history_manifest|storage_budget|candidate_promotion|history_search|selective_merge|merge_conflicts|revision_restore|version_diff|branch_switch|^governance\.|^docs\."
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-release -j 16
ctest --preset windows-msvc-core-release -j 16 -R "history_integration"
```

Expected: `workspace_history_integration_check: OK` with per-operation counts; `test_history_integration` passes.
Contract: [contracts/history-gate.md](contracts/history-gate.md).
