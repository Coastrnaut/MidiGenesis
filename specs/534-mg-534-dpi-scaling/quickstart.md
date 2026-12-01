# Quickstart: MG-534

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "test_dpi_scaling" -V
```

Expected: four runs (100/125/150/200%), device pixel ratio as requested, 0 clipped controls at both font sizes, every hit probe selects the drawn item. Owner (optional): open the studio on real monitors at 125/150/200% and with Windows "Make text bigger", record separately.
