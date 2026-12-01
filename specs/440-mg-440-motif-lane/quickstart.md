# Quickstart: MG-440 Motif lane

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -j 16 -R "core.motif_lane|test_motif_lane_panel"
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R motif_lane
```

Expected: all pass; `core.motif_lane` prints `motif_lane_check: OK`.
