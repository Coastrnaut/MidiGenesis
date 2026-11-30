# Quickstart: validate MG-237

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug
ctest --preset windows-msvc-debug -R "test_integer_sequences|test_catalog|cli.catalog" --output-on-failure
```

Expected: the six sequences match the hand-written prefixes and independent constructions; generic rules and each
mapping property hold over 6 x 5 seeds x 5 contexts; each property fails for the other strategies and the seven
named existing ones; typed errors; `226 strategies`; baseline unchanged. Then the full Debug, Release and core
presets with logs in `.autonomy/evidence/MG-237/`. See [contracts/integer-sequences-api.md](contracts/integer-sequences-api.md).
