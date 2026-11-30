# Quickstart: MG-159 MGL patches

```powershell
cmake --build --preset windows-msvc-debug --target test_mgl_transaction mgl_core_check
ctest --preset windows-msvc-debug -R "mgl_transaction|core.mgl_standalone"
```

Expected: every op matches its hand-computed expectation; failing, stale and lock-conflicting patches leave the project
byte-identical; undo restores it exactly. Full gates per CLAUDE.md with evidence in `.autonomy/evidence/MG-159/`.
