# Quickstart: MG-536 validation

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "test_reduced_motion|test_studio|test_keyboard_action_map|test_accessible_naming|ux\." -j 16
```

Expected: 0 failures. Manual (owner, MG-540): turn off "Show animations in Windows", start the studio and open menus.
