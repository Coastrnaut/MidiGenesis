# Quickstart: MG-424 validation

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core\.pianoroll_|test_layered_roll|test_velocity_lane|test_expression_lane|production" -j 16
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "core\.pianoroll_" -j 16
```

Expected: `pianoroll_expression_check: OK`, `test_expression_lane` passing; existing production export tests unchanged.
Contract: [contracts/expression-contract.md](contracts/expression-contract.md).
