# Quickstart: validate MG-231

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug
ctest --preset windows-msvc-debug -R "test_rhythm_grammar|test_catalog|cli.catalog" --output-on-failure
```

Expected: rational onset/accent fixtures for variants 1 and 2 match in 4/4, 3/4 and 6/8; each grammar property holds
for its strategy over 5 seeds x 4 contexts and fails for the other strategies and the named existing ones; typed
errors; `183 -> 190 strategies`; baseline unchanged. Then the full Debug, Release and core presets with logs in
`.autonomy/evidence/MG-231/`. See [contracts/rhythm-grammar-api.md](contracts/rhythm-grammar-api.md).