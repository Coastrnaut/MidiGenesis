# Quickstart: validate MG-229

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug
ctest --preset windows-msvc-debug -R "test_counterpoint_expansion|test_catalog|cli.catalog" --output-on-failure
```

Expected: shared playability/independence rules and each species rule hold for 7 strategies x 5 seeds x
4 contexts; the rule matrix is diagonal; typed errors for narrow registers and short spans;
`midigenesis catalog` prints `177 strategies`; baseline unchanged. Then the full Debug, Release and core
presets with logs in `.autonomy/evidence/MG-229/`.
