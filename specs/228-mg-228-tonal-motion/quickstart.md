# Quickstart: validate MG-228

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug
ctest --preset windows-msvc-debug -R "test_tonal_motion|test_harmonic_progressions|test_catalog|cli.catalog" --output-on-failure
```

Expected: plans valid with a cadence per key segment, notes equal plans, strategy rules diagonal,
typed errors; `hp_*` fixtures unchanged after the renderer became public; `midigenesis catalog`
prints `170 strategies`. Then the full Debug, Release and core presets with logs in
`.autonomy/evidence/MG-228/`.
