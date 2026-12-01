# Quickstart: MG-409 Track layer model

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -j 16 -R "core.pianoroll_(layers|scene|viewport)|test_layered_roll_raster"
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -j 16 -R "core.pianoroll_"
```

Expected: `core.pianoroll_layers` prints `pianoroll_layers_check: OK` with counts for random operations
(song byte-identical), reopen round trip, mute/visibility independence and refusals. Evidence in
`.autonomy/evidence/MG-409/`.
