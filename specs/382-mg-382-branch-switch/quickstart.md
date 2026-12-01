# Quickstart: MG-382 Branch switch

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "branch_switch|workspace_|edit_sync|candidate|workbench|composer" -j 16
cmake --preset windows-msvc-core; cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "workspace_branch_switch|edit_sync|candidate" -j 16
```

Expected: `core.workspace_branch_switch_standalone` and `gui.test_studio_branch_switch` pass; the cross-branch section
reports 0 versions/decisions/events written for every refused path. See contracts/branch-switch.md.
