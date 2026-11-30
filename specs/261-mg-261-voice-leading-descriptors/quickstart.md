# Quickstart: MG-261

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug -j 24
ctest --preset windows-msvc-debug -R "test_metric_|core.metric|oracle.metric_families|benchmark.round1" --output-on-failure
```

Expected: inversion fixture cost 0 vs baseline 4-semitone motion; DP equals brute force on generated sets;
crossing/spacing/tendency/parallel hand values; style interpretation below/within/above; unknowns;
oracle 0 mismatches; baseline 0 differences; 63 metrics.
Declare a style on a project: composition metadata `analysis.style` = `common_practice`, `pop_rock` or `electronic`.
