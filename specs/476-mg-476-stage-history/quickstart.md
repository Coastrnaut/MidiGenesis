# Quickstart: MG-476 Stage history

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core.stage_history|test_stage_history_panel" -j 16
cmake --build --preset windows-msvc-core-release -j 16
ctest --preset windows-msvc-core-release -R core.stage_history
```

Expected: `stage_history_check: OK`. See [contracts/stage-history.md](contracts/stage-history.md).
