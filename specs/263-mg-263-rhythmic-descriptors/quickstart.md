# Quickstart: MG-263

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug -j 24
ctest --preset windows-msvc-debug -R "test_metric_|core.metric|oracle.metric_families|benchmark.round1" --output-on-failure
```

Expected: LHL 0 / 11/7 (4/4), 1.2 (3/4), 0 vs 1/3 (same onsets in 3/4 vs 6/8); accent r 0.904534 vs
baseline 0.5; entropy 2 bits; IOI histogram {2: 7}; duration entropy 1.5 bits; similarity 0.875 vs
baseline 2/3; declared swing reproduces straight values; tempo invariance; unknowns; oracle 0
mismatches; 74 metrics. Declare swing: composition metadata `analysis.swing` = `0.6667`.
