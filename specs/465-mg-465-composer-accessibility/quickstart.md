# Quickstart: MG-465 Composer accessibility

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core.composer_access|test_composer_accessibility|test_dock_consolidation|test_accessib|test_focus_traversal|test_keyboard_action_map|ux\."
cmake --build --preset windows-msvc-core-release -j 16
ctest --preset windows-msvc-core-release -R core.composer_access
```

Expected: catalogue OK; in the Studio 2.0 window every composer tab and catalogued control is present, named,
keyboard-reachable, without access-key clashes with the menu bar; composer outcomes produce alerts; regressions pass.
