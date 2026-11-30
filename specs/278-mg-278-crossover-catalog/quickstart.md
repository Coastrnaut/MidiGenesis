# Quickstart: MG-278

```powershell
cmake --build --preset windows-msvc-debug
ctest --preset windows-msvc-debug -R "test_crossover_catalog|test_evolution|test_campaign" --output-on-failure
```

Expected: at least 500 children with 0 validation errors; every note and chord has an origin and every unrepaired
B origin matches the formulas exactly; A's locked material is unchanged; incompatible, no_material, locked and
bad_options cases are refused; the round-1 tests are unchanged. See [data-model.md](data-model.md).
