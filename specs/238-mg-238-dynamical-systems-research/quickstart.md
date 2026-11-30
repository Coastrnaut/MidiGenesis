# Quickstart: validate MG-238

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug
ctest --preset windows-msvc-debug -R "test_dynamical_systems|test_catalog|cli.catalog" --output-on-failure
python -I scripts/research_check.py
```

Expected: every system passes its independent numeric references; generic rules and each mapping property hold over
6 x 5 seeds x 5 contexts; each property fails for the other strategies and the six named existing ones; typed errors;
`232 strategies`; baseline unchanged; the research register validates with S088-S094. Then the full Debug, Release and
core presets with logs in `.autonomy/evidence/MG-238/`. See [contracts/dynamical-systems-api.md](contracts/dynamical-systems-api.md)
and [data-model.md](data-model.md).
