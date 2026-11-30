# Quickstart: MG-274

```powershell
cmake --build --preset windows-msvc-debug
ctest --preset windows-msvc-debug -R "test_ranking|oracle.multiobjective_ranking|test_calibration|core.metric" --output-on-failure
build\windows-msvc\Debug\metric_tool.exe rank-synthetic
```

Expected: hand-built fixture fronts match; oracle "0 mismatches" under both policies; unknown objectives listed
and incomparable by default; no candidate ranked above one dominating it for any tested weights; archive size and
distance respected; unknown metric ids and bad options refused. See [data-model.md](data-model.md) and
[contracts/ranking-api.md](contracts/ranking-api.md).
