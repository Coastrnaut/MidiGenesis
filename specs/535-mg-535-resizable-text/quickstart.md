# Quickstart: MG-535 validation

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "test_text_scale|test_keyboard_action_map|test_accessible_naming|test_focus_traversal|ux\." -j 16
```

Expected: 0 failures. Manual (owner, MG-540): set Windows text size to 200 % and review each workspace.
