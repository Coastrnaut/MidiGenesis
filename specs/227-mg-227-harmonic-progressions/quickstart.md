# Quickstart: validate MG-227

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug
ctest --preset windows-msvc-debug -R "test_harmonic_progressions|test_catalog|cli.catalog" --output-on-failure
```

Expected: every map rule holds for 5 seeds x 4 contexts and the decoded notes equal the map; the
rule matrix is diagonal; typed errors for missing harmony, narrow register and short spans;
`midigenesis catalog` prints `164 strategies`; 118 baseline fingerprints unchanged. Then run the full
Debug, Release and core presets and store logs under `.autonomy/evidence/MG-227/`.
