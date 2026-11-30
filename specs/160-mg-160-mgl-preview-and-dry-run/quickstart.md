# Quickstart: MG-160 MGL preview and dry run

```powershell
cmake --build --preset windows-msvc-debug --target test_mgl_preview mgl_core_check
ctest --preset windows-msvc-debug -R "mgl_preview|core.mgl_standalone"
```

Expected: zero generator calls, byte-identical inputs, estimates equal hand-computed values, dry-run verdicts equal apply
verdicts, 2,000-bar preview < 1 s. Full gates per CLAUDE.md with evidence in `.autonomy/evidence/MG-160/`.
