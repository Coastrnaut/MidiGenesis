# Quickstart: validate MG-235

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug
ctest --preset windows-msvc-debug -R "test_accompaniment_textures|test_catalog|cli.catalog" --output-on-failure
```

Expected: generic rules and each stroke-layout property hold over 6 x 5 seeds x 5 contexts; each property fails for
the other strategies and for `comp_block`, `comp_broken`, `comp_ostinato`, `comp_comping`, `comp_alberti`; typed
errors; `214 strategies`; baseline unchanged. Then the full Debug, Release and core presets with logs in
`.autonomy/evidence/MG-235/`. See [contracts/accompaniment-textures-api.md](contracts/accompaniment-textures-api.md).
