# Quickstart: MG-603 validation

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 6
$env:QT_QPA_PLATFORM = "offscreen"
ctest --preset windows-msvc-release -R "^(core\.shell_guided_tour|test_guided_tour|test_start_screen)$" -j 6
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-release -j 6
ctest --preset windows-msvc-core-release -R "^core\.shell_guided_tour$"
```

Expected: all pass; the GUI test reports 0 pointer events in the keyboard journeys and no network object.
