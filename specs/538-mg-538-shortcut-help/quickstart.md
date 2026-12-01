# Quickstart: MG-538 validation

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "test_shortcut_help|test_keyboard_action_map|test_accessible_naming|test_focus_traversal|ux\." -j 16
```

Expected: 0 failures. Manual (owner, MG-540): press F1, search, and read rows with Narrator.
