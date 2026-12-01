# Quickstart: MG-419 validation

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core\.pianoroll_|test_layered_roll|timeline" -j 16
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "core\.pianoroll_|timeline" -j 16
```

Expected: `pianoroll_selection_check: OK`, `test_layered_roll_selection` passing, earlier pianoroll and timeline tests
unchanged. Contract: [contracts/selection-contract.md](contracts/selection-contract.md).
