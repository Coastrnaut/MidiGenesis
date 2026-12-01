# Quickstart: MG-438 Track management

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -j 16 -R "core.track_ops|test_track_manager_panel|test_core_model|regression"
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "track_ops"
```

Expected results:

- All tests pass.
- `core.track_ops` prints `track_ops_check: OK`.
- The panel test confirms the following:
  - Cancel leaves the song unchanged.
  - "Remove track" removes the track as one undo step.
  - Undo restores the song exactly.
