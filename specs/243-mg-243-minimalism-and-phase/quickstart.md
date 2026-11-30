# Quickstart: validate MG-243

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug
ctest --preset windows-msvc-debug -R "test_minimalism_phase|test_catalog|cli.catalog|governance.research_register" --output-on-failure
```

Expected: phase offsets cycle with period 2N and visit every offset; successor permutations equal the standard
library's and wrap after the multinomial count; duration parts are valid; each process rule holds over 5 x 5 seeds x 5
contexts and fails for the other strategies and the six named existing ones; typed errors; `249 strategies`; baseline
unchanged. Then the full Debug, Release and core presets with logs in `.autonomy/evidence/MG-243/`. See
[contracts/minimalism-phase-api.md](contracts/minimalism-phase-api.md) and [data-model.md](data-model.md).
