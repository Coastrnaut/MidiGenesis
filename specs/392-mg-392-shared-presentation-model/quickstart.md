# Quickstart: MG-392

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core.shell_presentation|test_shell_presentation|test_studio|test_keyboard_action_map" -j 16
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R core.shell_presentation
```

Expected: `shell_presentation_check: OK` and all Qt tests pass. See [contracts](contracts/presentation-contract.md).
