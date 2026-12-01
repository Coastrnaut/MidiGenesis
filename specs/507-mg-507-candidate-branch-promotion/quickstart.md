# Quickstart: MG-507

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "candidate_branch_promotion|candidate_decisions_panel|workspace_candidate_promotion" -j 16
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-release -j 16
ctest --preset windows-msvc-core-release -R candidate_branch_promotion
```

Expected: `candidate_branch_promotion_check: OK`; the panel test passes offscreen. See contracts/candidate-branch.md.
