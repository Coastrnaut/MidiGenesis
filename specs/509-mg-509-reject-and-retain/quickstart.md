# Quickstart: MG-509

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "candidate_rejection|workspace_storage_budget|candidate_decisions_panel" -j 16
cmake --build --preset windows-msvc-core-release -j 16
ctest --preset windows-msvc-core-release -R "candidate_rejection|workspace_storage_budget"
```

Expected: `candidate_rejection_check: OK`. See contracts/candidate-rejection.md.
