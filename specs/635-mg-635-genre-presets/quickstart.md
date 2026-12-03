# Quickstart: MG-635

```powershell
cmake --preset windows-msvc; cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core.genre_presets|test_genre_profiles|test_analysis|catalog.integration|planner_forms|cli.presets|^docs\." -j 16
cmake --preset windows-msvc-core; cmake --build --preset windows-msvc-core-release -j 16
ctest --preset windows-msvc-core-release -R "core.genre_presets|catalog.integration" -j 16
python -I scripts/research_check.py
build\windows-msvc\Release\midigenesis.exe mgl compile tests\fixtures\mgl\genres\trap.mgl --out out\trap.mid   # no "gate: fail" line
```

Expected: every listed test passes; research check OK; `midigenesis presets` ends with "57 presets".
