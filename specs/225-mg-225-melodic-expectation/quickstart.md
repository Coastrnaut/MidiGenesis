# Quickstart: validate MG-225

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug -j 24
ctest --preset windows-msvc-debug -R "test_melodic_expectation|test_catalog|cli.catalog" --output-on-failure
```

Expected: reference scores, bounds and invariance pass; signatures 25/25; matrix diagonal;
`midigenesis catalog` prints `150 strategies`; baseline unchanged. Read
`.autonomy/evidence/MG-225/independent-review.md` for the review record. Then the full presets.
