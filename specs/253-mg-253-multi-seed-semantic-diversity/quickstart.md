# Quickstart: MG-253

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "catalog|baseline|cli"
cmake --preset windows-msvc-core; cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "core|catalog"
```

Expected: `catalog.semantic_diversity` prints `semantic diversity: 292 strategies, 0 violations, report fresh`;
`catalog.semantic_diversity_negative` prints `diversity selftest: all N defects detected`.
After an intended change: `catalog_tool diversity-report <repo root>` and review `docs/catalog/semantic-diversity.md`.
