# Quickstart: MG-258

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug -j 24
ctest --preset windows-msvc-debug -R "test_metric_pitch|test_metric_registry|core.metric|oracle.metric_families" --output-on-failure
build/windows-msvc/Debug/metric_tool.exe dump c_major_song   # inspect notes + pitch values
```

Expected: analytic values match hand arithmetic; transposed fixtures equal; empty/drums-only unknown; oracle 0 mismatches; baseline 0 differences; registry 45 metrics.
Docs after registry changes: `build/windows-msvc/Debug/metric_tool.exe write-docs docs/metrics`.
