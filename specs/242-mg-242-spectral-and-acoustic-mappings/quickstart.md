# Quickstart: validate MG-242

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug
ctest --preset windows-msvc-debug -R "test_spectral_mappings|test_catalog|cli.catalog|governance.research_register" --output-on-failure
```

Expected: reference computations agree with the independent formulas and constants (440 Hz, 261.6256 Hz, 1901.955
cents, B = 0 equals harmonic, beat of 440/441 Hz = 1 Hz); each strategy property holds over 5 x 5 seeds x 5 contexts
and fails for the other strategies and the six named existing ones; typed errors; `252 strategies`; baseline
unchanged; the register validates with S112-S113. Then the full Debug, Release and core presets with logs in
`.autonomy/evidence/MG-242/`. See [contracts/spectral-mappings-api.md](contracts/spectral-mappings-api.md) and
[data-model.md](data-model.md).
