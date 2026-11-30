# Quickstart: MG-408 Viewport coordinates

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -j 16 -R "core.pianoroll_(viewport|scene)|test_layered_roll_raster"
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -j 16 -R "core.pianoroll_(viewport|scene)"
```

Expected: `core.pianoroll_viewport` prints `pianoroll_viewport_check: OK` with counts of round trips, zoom trials,
grid lines and refused viewports; MG-407 tests still pass. Evidence in `.autonomy/evidence/MG-408/`.
