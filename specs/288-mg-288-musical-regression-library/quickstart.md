# Quickstart: MG-288

```powershell
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug --target regression_tool
build\windows-msvc-core\tests\Debug\regression_tool.exe check .          # expect "regression: OK ..."
build\windows-msvc-core\tests\Debug\regression_tool.exe report .         # contrasts with measured margins
build\windows-msvc-core\tests\Debug\regression_tool.exe selftest . $env:TEMP\mg-reg   # every perturbation detected
build\windows-msvc-core\tests\Debug\regression_tool.exe repin .          # refused: exit 2 (no reason)
ctest --preset windows-msvc-core-debug -R regression
```

Intended behaviour change: `regression_tool repin . --reason "<why>"` writes `library_v2.txt`; commit it with the
change. See [contracts/regression-tool.md](contracts/regression-tool.md) and `docs/guides/regression-library.md`.
