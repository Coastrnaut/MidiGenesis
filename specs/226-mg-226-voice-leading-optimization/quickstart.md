# Quickstart: validate MG-226

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug
ctest --preset windows-msvc-debug -R "test_voice_leading|test_catalog|cli.catalog" --output-on-failure
```

Expected: oracle equality on all small cases; signatures 5/5 per strategy and the matrix diagonal;
typed errors for the narrow register and missing harmony; `midigenesis catalog` prints
`156 strategies`; 118 baseline fingerprints unchanged. Then run the full Debug, Release and
Qt-free core presets and store logs under `.autonomy/evidence/MG-226/`.
