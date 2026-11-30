# Quickstart: validate MG-245

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug
ctest --preset windows-msvc-debug -R "test_narrative_energy|test_catalog|cli.catalog|governance.research_register" --output-on-failure
```

Expected: realisation arithmetic by hand and the bound over a 1001-point sweep; every target curve equals one of its
declared parameterisations and has the declared shape; per-bar onsets, velocity and highest rank equal the
realisation of the target and the energy read from the notes is within the bound, over 5 x 5 seeds x 5 contexts; each
rule fails for the other strategies and the six named existing ones; typed errors; `260 strategies`; baseline
unchanged. Then the full Debug, Release and core presets with logs in `.autonomy/evidence/MG-245/`. See
[contracts/narrative-energy-api.md](contracts/narrative-energy-api.md) and [data-model.md](data-model.md).
