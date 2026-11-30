# Quickstart: MG-164 MGL coverage

```powershell
cmake --build --preset windows-msvc-debug --target midigenesis test_mgl_coverage mgl_core_check
ctest --preset windows-msvc-debug -R "test_mgl_coverage|test_mgl_compiler|cli.mgl_coverage|core.mgl_standalone"
build\windows-msvc\Debug\midigenesis.exe mgl coverage
```

Expected: ≥ 100 counted constructs, every catalog id exercised, historical compile tests unchanged. Contract:
[contracts/coverage.md](contracts/coverage.md).
