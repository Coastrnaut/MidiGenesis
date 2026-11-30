# Quickstart: MG-257 validation

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug -j 24
ctest --preset windows-msvc-debug -R "test_metric_registry|core.metric_baseline|test_analysis" --output-on-failure
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug -j 24
ctest --preset windows-msvc-core-debug -R core.metric_baseline --output-on-failure
```

Expected: registry lists 39 baseline specs, count queryable; `check` reports 0 differences.
Negative: copy `tests/fixtures/metrics/baseline_v1.txt`, rename one ID or change one digit; the unit test's
mutation cases (and `diffSnapshots`) report the fixture and metric.
Regenerate docs after registry changes: `build/windows-msvc/tests/Debug/metric_tool.exe write-docs docs/metrics`.
