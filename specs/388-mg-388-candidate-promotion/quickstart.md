# Quickstart: MG-388 Candidate promotion

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -j 16 -R "candidate_promotion|test_studio_promotion|history_search|selective_merge|workbench|^ux\.|^docs\.|^governance\."
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -j 16 -R "candidate_promotion|selective_merge|workbench"
```

Expected: `workspace_candidate_promotion_check: OK` - an alternative promotion leaves every other branch, name and stored
content unchanged and the candidate's hash identical; staging writes nothing; an accepted patch adds one version on the
target with the candidate as second parent and a promote decision; stale, locked, conflicting, non-candidate, wrong-hash,
wrong-record, duplicate-name, agent and read-only cases are refused with nothing written. `test_studio_promotion` passes.
Contract: [contracts/candidate-promotion.md](contracts/candidate-promotion.md).
