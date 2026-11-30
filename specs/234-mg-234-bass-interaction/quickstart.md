# Quickstart: validate MG-234

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug
ctest --preset windows-msvc-debug -R "test_bass_interaction|test_catalog|cli.catalog" --output-on-failure
```

Expected: the guide lead equals its independent re-derivation; generic validity and each structural property hold
over 6 x 5 seeds x 5 contexts and each property fails for the other strategies and for `bass_walking`,
`bass_pedal`, `bass_syncopated`, `bass_root_fifth`, `tresillo_bass`; directly supplied leads give contrary motion;
typed errors; `208 strategies`; baseline unchanged. Then the full Debug, Release and core presets with logs in
`.autonomy/evidence/MG-234/`. See [contracts/bass-interaction-api.md](contracts/bass-interaction-api.md).
