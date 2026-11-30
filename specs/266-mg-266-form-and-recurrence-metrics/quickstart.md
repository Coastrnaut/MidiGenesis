# Quickstart: MG-266

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug
ctest --preset windows-msvc-debug -R "test_metric_form|core.metric|oracle.metric_families|benchmark.round1" --output-on-failure
```

Expected: AABA mean similarity 0.4, coverage 0.75, recurrence 0.75, novelty 0.4, section contrast 2.3/3;
transposed second A identical; shuffled control coverage 0 and novelty 1/6 with mean and recurrence
unchanged; phrases 4,4,4,4 -> entropy 0 and 4,4,8,2 -> 1.5 bits; 2,000-bar piece capped at 256 bars in
under one second; unknowns; oracle 0 mismatches; 92 metrics. See [data-model.md](data-model.md).
