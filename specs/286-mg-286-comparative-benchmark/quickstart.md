# Quickstart: MG-286

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "comparative|evaluation|protocol"
build\windows-msvc\Release\compare_tool.exe run --out docs\benchmarks\round2-comparative-tuning.json
build\windows-msvc\Release\compare_tool.exe check .
```

Expected: tests pass; the report lists 360 cells, the A1 vs A0, A2 vs A1 and A3 vs A1 comparisons for O1..O5,
four blocked real-model arms, cost 0, and the disclaimer "metric differences, not quality claims".
