# Quickstart: MG-562 Crash during manual edit

```powershell
cmake --build --preset windows-msvc-release -j 6 --target test_crash_during_manual_edit fault_edit_child
ctest --preset windows-msvc-release -R "^test_crash_during_manual_edit$" --output-on-failure
```

Expected: `duringDrag`, `duringDebounce`, `afterMaximumDelay`, `acknowledgedEdit`, `everyCommitStatement`, `sensitivity`
pass; `MG-562 ...` lines give head, versions and badge per kill. No window is shown (offscreen). Process-kill simulation
only.
