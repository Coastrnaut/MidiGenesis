# Quickstart: validate MG-224

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug -j 24
ctest --preset windows-msvc-debug -R "test_phrase_architecture|test_catalog|cli.catalog" --output-on-failure
```

Expected: plan table 24/24, signatures distinct, cadence and material checks pass on 5 seeds x 5
contexts, predicate matrix diagonal, `midigenesis catalog` prints `145 strategies`, baseline
unchanged. Then the full Debug, Release and Qt-free core presets.
