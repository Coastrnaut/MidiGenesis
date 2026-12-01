# Quickstart: MG-439 Harmony lane

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -j 16 -R "core.harmony_lane|test_harmony_lane_panel|test_edit"
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R harmony_lane
```

Expected: all pass; `core.harmony_lane` prints `harmony_lane_check: OK`.
