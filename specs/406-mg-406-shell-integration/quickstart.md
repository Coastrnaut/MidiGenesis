# Quickstart: MG-406

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "^(core\.shell_integration|test_shell_parity|test_provider_entrypoints|test_keyboard_action_map)$"
cmake --build --preset windows-msvc-core-debug -j 16; ctest --preset windows-msvc-core-debug -R core.shell
```

Expected: all pass; `test_shell_parity` prints the parity summary (0 missing, 0 key differences). Manual: start the
studio without flags (Studio 2.0) and with `--shell=classic` (classic studio).
