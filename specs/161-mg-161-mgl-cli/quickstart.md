# Quickstart: MG-161 MGL CLI

```powershell
cmake --build --preset windows-msvc-debug --target midigenesis test_mgl_cli mgl_core_check
ctest --preset windows-msvc-debug -R "cli.mgl_|mgl_cli|core.mgl_standalone"
build\windows-msvc\Debug\midigenesis.exe mgl validate tests\fixtures\mgl\compile\reference.mgl
build\windows-msvc\Debug\midigenesis.exe mgl compile tests\fixtures\mgl\compile\reference.mgl --seed 7 --out ref.mid
```

Expected: all `cli.mgl_*` tests pass with their exact exit codes. Full gates with evidence in `.autonomy/evidence/MG-161/`.
