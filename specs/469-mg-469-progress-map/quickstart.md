# Quickstart: MG-469 Progress map

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "agentviz_progress_map|test_progress_map_panel" -j 16
cmake --build --preset windows-msvc-core-release -j 16
ctest --preset windows-msvc-core-release -R agentviz_progress_map
```

Expected: `agentviz_progress_map_check: OK` (every status reached, oracle equal, no percent, missing-track row, zero
writes) and the panel test passes. See [contract](contracts/progress-map.md).
