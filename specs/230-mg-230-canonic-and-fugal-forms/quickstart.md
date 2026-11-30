# Quickstart: validate MG-230

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug
ctest --preset windows-msvc-debug -R "test_canonic_forms|test_catalog|cli.catalog" --output-on-failure
```

Expected: the shared rules (FR-002) and each form's interval/time relationship oracle hold for 6 forms x 5 seeds
x 4 contexts; each oracle fails for the other forms and for `canon_at_octave`, `mirror_canon`, `crab_canon`;
typed errors for narrow registers, short spans and unknown ids; `midigenesis catalog` prints `183 strategies`;
the 118 baseline fingerprints are unchanged. Then the full Debug, Release and core presets with logs in
`.autonomy/evidence/MG-230/`. See [contracts/canonic-forms-api.md](contracts/canonic-forms-api.md).
