# Quickstart: validate MG-233

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug
ctest --preset windows-msvc-debug -R "test_percussion_composition|test_catalog|cli.catalog" --output-on-failure
```

Expected: the kit map equals the independent GM table; every hit uses a key from its strategy's set on the step grid;
each structural property holds over 6 x 5 seeds x 4 contexts and fails for the other strategies and for
`drums_breakbeat`, `drums_rock`, `euclid_drum_layers`; a Drums track is assigned channel index 9; typed errors;
`202 strategies`; baseline unchanged. Then the full Debug, Release and core presets with logs in
`.autonomy/evidence/MG-233/`. See [contracts/percussion-composition-api.md](contracts/percussion-composition-api.md).