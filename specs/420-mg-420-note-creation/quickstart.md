# Quickstart: MG-420 validation

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core\.pianoroll_|test_layered_roll|timeline" -j 16
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "core\.pianoroll_|timeline" -j 16
```

Expected: `pianoroll_create_check: OK`, `test_layered_roll_create` passing; earlier tests unchanged.
Contract: [contracts/create-contract.md](contracts/create-contract.md).
