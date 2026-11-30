# Quickstart: MG-279

```powershell
cmake --build --preset windows-msvc-debug
ctest --preset windows-msvc-debug -R "test_diversity_search|test_mutation_catalog|test_evolution" --output-on-failure
```

Expected: the novelty, grid and crowding oracles match exactly; toy quality-diversity search reaches 100/100 cells with the exact
score; toy novelty search covers at least 60 cells; crowding keeps both peaks; composition search gives valid,
lock-preserving, deterministic candidates and a JSON report. See [data-model.md](data-model.md).
