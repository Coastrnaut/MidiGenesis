# Quickstart: MG-407 Render architecture

Prerequisites: Visual Studio 2022 x64 toolchain, Qt 6.5+ msvc x64 (Release preset), Python 3.10+.

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -j 16 -R "core.pianoroll_scene|test_layered_roll_raster"
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -j 16 -R core.pianoroll_scene
```

Expected:

- `core.pianoroll_scene` prints `pianoroll_scene_check: OK` (scene build, brute-force query oracle over 1,000
  random windows on 100,000 notes, examined < 10%, hit tests, draw-list determinism and clipping, recording backend).
- `test_layered_roll_raster` passes: same command log for recording and QPainter backends, QImage and replayed
  QPicture pixels identical, sampled pixels match note fills.
- The core-only build links no Qt (existing architecture check in src/CMakeLists.txt).

Evidence: logs in `.autonomy/evidence/MG-407/`.
