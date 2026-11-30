# Quickstart: MG-270

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug
ctest --preset windows-msvc-debug -R "test_diversity|test_analysis|core.metric|oracle.metric_families|benchmark.round1" --output-on-failure
```

Expected: transposed / augmented / re-tempo copies similarity 1 with located matches; half overlap 7/31;
unrelated 0; batch duplicate rate 2/5 with nearest distance 0 for the copies; coverage 1/3; unapproved
provenance refused; short pieces unknown; every report carries the disclaimer; oracle 0 mismatches;
registry still 110. See [data-model.md](data-model.md).
