# Quickstart: MG-157 MGL compiler

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-debug --target test_mgl_compiler mgl_core_check
ctest --preset windows-msvc-debug -R "mgl_compiler|core.mgl_standalone"
```

Expected: `test_mgl_compiler` passes (exact fixture equals oracle, reference MIDI digest stable, negative manifest refused,
locks preserved); `core.mgl_standalone` prints `mgl_check: OK`. Full gates per CLAUDE.md, evidence in `.autonomy/evidence/MG-157/`.
