# Quickstart: MG-267

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug
ctest --preset windows-msvc-debug -R "test_metric_development|core.metric|oracle.metric_families|benchmark.round1" --output-on-failure
```

Expected: developed fixture classes repeat, inversion, retrograde, retrograde_inversion, augmentation,
diminution, variation, other; edit distance 2.125; diversity 7; return timing 14/3; novelty 23/32; balance
0.4375. Shuffled control: 3.875, 0, unknown, 1, 0. Single-transform fixtures classified; unknowns; oracle 0
mismatches; 97 metrics. See [data-model.md](data-model.md).
