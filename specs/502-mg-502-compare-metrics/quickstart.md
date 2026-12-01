# Quickstart: MG-502 Compare metrics

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core.compare_metrics|test_compare_metrics_panel"
cmake --build --preset windows-msvc-core-release -j 16
ctest --preset windows-msvc-core-release -R core.compare_metrics
```

Expected: `compare_metrics_check: OK`; the panel test passes offscreen. See [contracts/compare-metrics.md](contracts/compare-metrics.md).
