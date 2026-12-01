# Quickstart: MG-441 Energy curve

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -j 16 -R "core.energy_curve|test_energy_curve_panel|test_evaluation"
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R energy_curve
```

Expected: all pass; `core.energy_curve` prints `energy_curve_check: OK`.
