# Quickstart: MG-384 Selective merge

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "workspace_selective_merge|workspace_|edit_paths" -j 16
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "workspace_selective_merge" -j 16
```

Expected: `workspace_selective_merge_check: OK` (rule table, scope, locks, renumbering, plan, refusals, commit with two
parents and a clean graph check, 300-scenario oracle). See contracts/selective-merge.md.
