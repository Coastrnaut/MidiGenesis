# Quickstart: MG-528

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "test_focus_traversal|test_keyboard_action_map|test_studio|ux\." -j 16
```

Expected: everything passes. The test log lists the region order and the number of controls scanned for traps.

Optional owner check (not automated evidence): open the studio, press F6 several times and watch focus jump between the regions. Then Tab through one region.
