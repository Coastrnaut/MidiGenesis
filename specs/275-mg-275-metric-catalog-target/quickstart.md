# Quickstart: MG-275

```powershell
cmake --build --preset windows-msvc-debug
build\windows-msvc\Debug\metric_tool.exe catalog-check .
ctest --preset windows-msvc-debug -R "test_metric_catalog|core.metric_catalog_target|core.metric_baseline|governance.protocol|test_metric_registry" --output-on-failure
```

Expected: 110 registered, 110 unique, 106 distinct after dedup (4 merged pairs), 0 field gaps, 0 untested ids;
every metric known on at least one fixture; generated docs current; baseline unchanged. See
[contracts/catalog-api.md](contracts/catalog-api.md).
