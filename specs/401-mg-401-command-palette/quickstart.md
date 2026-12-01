# Quickstart: MG-401

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core.shell_palette|test_command_palette|test_keyboard_action_map" -j 16
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R core.shell_palette
```

Expected: all pass. Manual (optional, owner): press Ctrl+K in the studio, type "bounce", press Enter.
