# Quickstart: MG-259

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug -j 24
ctest --preset windows-msvc-debug -R "test_metric_|core.metric|oracle.metric_families" --output-on-failure
```

Expected: toy-melody values exact; non-redundancy fixtures disagree with baseline as specified; unknowns; oracle 0 mismatches; baseline 0 differences; 51 metrics.
