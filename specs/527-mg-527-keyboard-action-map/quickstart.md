# Quickstart: MG-527

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "test_keyboard_action_map|test_studio|test_generator_browser|ux\." -j 16
python -I scripts/ux_inventory.py check --tool build/windows-msvc/tests/Release/ux_inventory.exe --models-dir models/manifests
```

Expected: all pass; the inventory shows 0 duplicate mnemonics, 0 shadowing shortcuts and 0 docks without a menu action. Optional owner check (not automated evidence): open the studio, press Alt+V, P, L to show the Library panel; Tools > Keyboard shortcuts to rebind a command.
