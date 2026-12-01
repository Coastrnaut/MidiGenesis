# Quickstart: MG-385 Three-way conflict UI contract

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "workspace_merge_conflicts|test_studio_merge|ux\.|keymap" -j 16
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "workspace_merge_conflicts" -j 16
```

Expected: `workspace_merge_conflicts_check: OK` and `test_studio_merge` passing; UX inventory and capability map
without drift. See contracts/conflict-contract.md.
