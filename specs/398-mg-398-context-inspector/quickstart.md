# Quickstart: MG-398

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core.shell_(inspector|layout)|test_context_inspector" -j 16
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "core.shell_(inspector|layout)"
```

Expected: all pass. Manual (optional, owner): `midigenesis_studio --shell=studio2`, Professional level, Edit workspace,
select notes in the roll; the Inspector dock on the right lists them.
