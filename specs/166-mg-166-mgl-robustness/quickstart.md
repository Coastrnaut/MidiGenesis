# Quickstart: MG-166 MGL robustness

```powershell
cmake --build --preset windows-msvc-debug --target test_mgl_robustness midigenesis mgl_core_check
ctest --preset windows-msvc-debug -R "test_mgl_robustness|cli.mgl_fuzz|core.mgl_standalone"
build\windows-msvc\Release\midigenesis.exe mgl fuzz --seed 7 --iterations 5000 tests\fixtures\mgl\corpus\exercises\ex02_chord_loop.mgl
```

Expected: zero findings; longer local campaigns use other seeds. Contract: [contracts/robustness.md](contracts/robustness.md).
