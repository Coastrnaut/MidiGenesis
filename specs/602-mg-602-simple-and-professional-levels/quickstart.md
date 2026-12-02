# Quickstart: MG-602 Simple and professional levels

```powershell
cmake --build --preset windows-msvc-release -j 6
ctest --preset windows-msvc-release -R "core.shell_levels|test_levels|test_review_hub|test_shell_levels" -j 6
cmake --build --preset windows-msvc-core-release -j 6
ctest --preset windows-msvc-core-release -R core.shell_levels
```

Expected: `shell_levels_check: OK`, `test_levels` all pass. See [contracts/levels.md](contracts/levels.md). Regenerating
the tables after a catalogue change: the generator used is recorded in the MG-602 evidence folder.
