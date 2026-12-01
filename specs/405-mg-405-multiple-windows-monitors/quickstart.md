# Quickstart: MG-405

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core.shell_aux_windows|test_aux_windows|shell|test_keyboard_action_map|test_focus_traversal" -j 16
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R core.shell_aux_windows
```

Expected: `shell_aux_windows_check: OK (...)`; the Qt suite passes. See the [contract](contracts/aux-windows-contract.md).
