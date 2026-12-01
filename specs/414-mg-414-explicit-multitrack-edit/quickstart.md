# Quickstart: MG-414 validation

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core\.pianoroll_|test_layered_roll" -j 16
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "core\.pianoroll_" -j 16
```

Expected: `pianoroll_multiedit_check: OK` (scope rules and texts; confirmation rule; randomized bulk edits with
injected stale targets apply fully or not at all; exact undo); `test_layered_roll_multiedit` passes.
