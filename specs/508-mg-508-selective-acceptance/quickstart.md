# Quickstart: MG-508

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "selective_acceptance|candidate_decisions_panel|workspace_selective_merge|workspace_candidate_promotion|candidate_branch_promotion" -j 16
cmake --build --preset windows-msvc-core-release -j 16
ctest --preset windows-msvc-core-release -R "selective_acceptance|workspace_selective_merge"
```

Expected: `selective_acceptance_check: OK`. See contracts/selective-acceptance.md.
