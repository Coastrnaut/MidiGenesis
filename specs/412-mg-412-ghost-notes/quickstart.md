# Quickstart: MG-412 validation

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core\.pianoroll_|test_layered_roll_raster" -j 16
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "core\.pianoroll_" -j 16
```

Expected: `pianoroll_ghosts_check: OK` (0 editable context candidates over random songs/pixels, focus returns no
context candidates, outline pass order, dimming on/off and floor, overlap composite differs); raster
`ghostOverlapOutlines` passes; MG-411 fixture unchanged.
