# Quickstart: MG-422 validation

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core\.pianoroll_|test_layered_roll" -j 16
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "core\.pianoroll_" -j 16
```

Expected: `pianoroll_clipboard_check: OK`, `test_layered_roll_clipboard` passing; earlier pianoroll tests unchanged.
Contract: [contracts/clipboard-contract.md](contracts/clipboard-contract.md).
