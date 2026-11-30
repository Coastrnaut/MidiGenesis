# Quickstart: MG-287

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "validity|evaluation"
build\windows-msvc\Release\validity_tool.exe run . --out docs\metrics\validity-study.json
build\windows-msvc\Release\validity_tool.exe check .
```

Expected: tests pass; the report marks the human sections "blocked", lists invariance, known-groups, gaming and
rank-stability results for every studied metric, and counts failures.
