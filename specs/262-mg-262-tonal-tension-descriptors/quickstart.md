# Quickstart: MG-262

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug -j 24
ctest --preset windows-msvc-debug -R "test_metric_|core.metric|oracle.metric_families|benchmark.round1" --output-on-failure
```

Expected: C-major worked distances (I 0, IV/V 1/3, F# 1.2879); dispersion C+G 0.0341 vs C+F# 1.0;
I-V7-I rise/fall in all 12 keys; correlation > 0.9 / < -0.9; resolution lag 1.5 bars; unknowns;
oracle 0 mismatches; baseline 0 differences; 68 metrics. See [contract](contracts/tension-metrics-api.md).
