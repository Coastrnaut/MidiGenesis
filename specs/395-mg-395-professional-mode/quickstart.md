# Quickstart: MG-395

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core.shell_layout|test_professional_mode|test_keyboard_action_map|test_workspace_switcher|test_simple_mode|ux\." -j 16
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R core.shell_layout
```

Expected: `shell_layout_check: OK (21 panels, 21 professional)`; Qt suites pass. See [contract](contracts/layout-contract.md).
