# Quickstart: MG-539 First-run accessibility

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "shell_first_run|test_first_run_accessibility|test_simple_mode|test_keyboard_action_map" -j 16
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R shell_first_run
```

Expected: the GUI journey reports `pointer events: 0`, a created song, a saved song (attached revision and unattached
file) and no network object. Manual run: `MidiGenesis.exe --shell=studio2` with fresh settings, then type, Ctrl+Enter,
Ctrl+S. An owner keyboard-only/Narrator pass is W7 of the MG-315 protocol and stays pending.
