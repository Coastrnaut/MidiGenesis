# Quickstart: MG-399

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core.shell_(consolidation|layout)|test_dock_consolidation|test_keyboard_action_map|test_focus_traversal|test_provider_studio|test_composer" -j 16
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "core.shell_(consolidation|layout)"
```

Expected: all pass. Manual (optional, owner): `midigenesis_studio --shell=studio2`, View > Panels > Models opens AI
providers > Setup.
