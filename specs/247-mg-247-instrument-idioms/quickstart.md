# Quickstart: validate MG-247

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "test_instrument_idioms|test_catalog|cli.catalog|baseline" --output-on-failure
```

Expected: ranges, tuning and fingering oracles by hand; each idiom property (hands, divisi, guitar fingering,
breaths, call/response) over 5 seeds x 5 contexts with >= 2 distinct outputs; each property fails for the other
strategies and the six named existing ones; typed errors; catalog +5; baseline unchanged. Logs in
`.autonomy/evidence/MG-247/`. See [contracts/instrument-idioms-api.md](contracts/instrument-idioms-api.md) and
[data-model.md](data-model.md).
