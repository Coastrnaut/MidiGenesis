# Quickstart: validate MG-223

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug -j 24
ctest --preset windows-msvc-debug -R "test_motif_transforms|test_melody_search|test_catalog|cli.catalog" --output-on-failure
```

Expected: reference and lock-aware fixtures match; identities hold on 50 seeds; distinctness matrix
diagonal; 12 strategies valid; `midigenesis catalog` prints `137 strategies`; baseline unchanged.
Then the full Debug, Release and Qt-free core presets.
