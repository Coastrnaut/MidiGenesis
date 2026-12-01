# Quickstart: MG-430 Large-score indexing

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "pianoroll_stress|pianoroll_scene|pianoroll_multitrack|pianoroll_ghosts|layered_roll_stress|layered_roll_raster" -j 16 --output-on-failure -V
build\windows-msvc\Release\roll_render_bench.exe --frames 60   # raster paint of the same fixture (MG-429 tool)
cmake --build --preset windows-msvc-core-debug -j 16; ctest --preset windows-msvc-core-debug -R pianoroll_stress
```

Expected: `pianoroll_stress_check: OK` with printed timings and host; copy the raw output into
.autonomy/evidence/MG-430/stress.log. Note: the core-only preset is a Debug build, so its timings are not comparable.
