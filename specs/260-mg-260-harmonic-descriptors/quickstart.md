# Quickstart: MG-260

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug -j 24
ctest --preset windows-msvc-debug -R "test_metric_|core.metric|oracle.metric_families" --output-on-failure
```

Expected: synthetic harmony values exact; declared tensions raise chord-tone duration without touching baseline; cadence types counted; unknowns; oracle 0 mismatches; baseline 0 differences; 57 metrics.
Declare tensions on a project: set composition metadata `analysis.tensions` to e.g. `2,9` (ninth, thirteenth).
