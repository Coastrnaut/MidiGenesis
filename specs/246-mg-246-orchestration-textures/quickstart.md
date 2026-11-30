# Quickstart: validate MG-246

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "test_orchestration_textures|test_catalog|cli.catalog|baseline" --output-on-failure
```

Expected: band arithmetic by hand; every strategy's role property (bands, rhythm, velocities, doubling, handoff,
antiphony, layering, foreground margin) over 5 seeds x 5 contexts with >= 2 distinct outputs; each property fails for
the other strategies and the six named existing ones; typed errors; catalog +6; baseline unchanged. Logs in
`.autonomy/evidence/MG-246/`. See [contracts/orchestration-textures-api.md](contracts/orchestration-textures-api.md)
and [data-model.md](data-model.md).
