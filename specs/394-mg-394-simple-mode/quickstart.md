# Quickstart: MG-394

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core.shell_simple|test_simple_mode|ux.studio2_first_song|ux.usability_baseline|test_workspace_switcher" -j 16
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R core.shell_simple
```

Expected: `shell_simple_check: OK`, `first song (studio2 simple): primary=2 outcome=completed runs=3 stable=yes`.
See [contract](contracts/simple-mode-contract.md).
