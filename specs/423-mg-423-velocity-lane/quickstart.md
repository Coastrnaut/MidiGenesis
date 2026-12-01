# Quickstart: MG-423 validation

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core\.pianoroll_|test_layered_roll|test_velocity_lane" -j 16
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "core\.pianoroll_" -j 16
```

Expected: `pianoroll_velocity_check: OK`, `test_velocity_lane` passing; earlier pianoroll tests unchanged.
Contract: [contracts/velocity-contract.md](contracts/velocity-contract.md).
