# Quickstart: MG-158 MGL decompiler

```powershell
cmake --build --preset windows-msvc-debug --target test_mgl_decompiler mgl_core_check
ctest --preset windows-msvc-debug -R "mgl_decompiler|core.mgl_standalone"
```

Expected: roundtrip projections equal for the rich fixture, generated songs and MIDI; the expected report matches; core check OK.
Full gates per CLAUDE.md with evidence in `.autonomy/evidence/MG-158/`.
