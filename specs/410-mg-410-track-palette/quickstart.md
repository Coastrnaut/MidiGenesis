# Quickstart: MG-410 Track palette

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -j 16 -R "core.pianoroll_|test_layered_roll_raster|design.tokens"
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -j 16 -R "core.pianoroll_"
```

Expected: `core.pianoroll_palette` prints `pianoroll_palette_check: OK`; `core.pianoroll_palette_oracle` prints
`palette oracle: ... 0 mismatches`; the raster test shows token colours, patterns, dashed locked outline and labels.
Evidence in `.autonomy/evidence/MG-410/`.
