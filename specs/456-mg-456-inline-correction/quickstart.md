# Quickstart: MG-456 Inline correction

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core.inline_correction|test_inline_correction_panel"
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R core.inline_correction
```

Expected: `inline_correction_check: OK`. See [contracts/inline-correction.md](contracts/inline-correction.md).
