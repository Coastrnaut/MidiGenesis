# Quickstart: MG-268

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug
ctest --preset windows-msvc-debug -R "test_metric_expressive|test_metric_form|core.metric|oracle.metric_families|benchmark.round1" --output-on-failure
```

Expected: contour +1 / -1; dynamic range 40 vs 0 for the alternating fixture (baseline 80/127); articulation
0.5 / 1.0; tempo deviation 1/9 and 0 for a single tempo; phrase-end lengthening 2.0 / 1.0; accent
consistency 1 / 0; constant velocity -> three velocity-based metrics unknown, three others known; oracle 0
mismatches; 103 metrics. See [data-model.md](data-model.md).
