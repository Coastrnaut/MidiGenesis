# Quickstart: validate MG-244

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug
ctest --preset windows-msvc-debug -R "test_algorithmic_form|test_catalog|cli.catalog|governance.research_register" --output-on-failure
```

Expected: transformations equal the hand-computed lines; plans for K = 8 are ABACABAA, T123412T, ABCDDCBA,
PSDDDDPt, abcdefga, 01233330 and the opening returns for K = 5..40; every form rule and exact duration hold over
5 x 5 seeds x 5 contexts and for K in {5, 6, 7, 13}; each rule fails for the other forms and the six named existing
strategies; typed errors; `255 strategies`; baseline unchanged. Then the full Debug, Release and core presets with
logs in `.autonomy/evidence/MG-244/`. See [contracts/algorithmic-form-api.md](contracts/algorithmic-form-api.md) and
[data-model.md](data-model.md).
