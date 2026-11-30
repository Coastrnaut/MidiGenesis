# Quickstart: validate MG-232

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug
ctest --preset windows-msvc-debug -R "test_groove_algorithms|test_catalog|cli.catalog" --output-on-failure
```

Expected: amount 0 is the identity for all six approaches; timing stays within floor(amount x pulse / 3) at amounts
0.25, 0.6, 1.0; each signature property holds at the default amount and fails for the other approaches,
`groove_swing_riff` and `drums_breakbeat`; typed errors; `196 strategies`; baseline unchanged. Then the full Debug,
Release and core presets with logs in `.autonomy/evidence/MG-232/`. See [contracts/groove-algorithms-api.md](contracts/groove-algorithms-api.md).