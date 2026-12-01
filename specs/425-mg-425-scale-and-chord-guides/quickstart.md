# Quickstart: MG-425 validation

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core\.pianoroll_|test_layered_roll|test_velocity_lane|test_expression_lane" -j 16
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "core\.pianoroll_" -j 16
```

Expected: `pianoroll_guides_check: OK`, `test_layered_roll_guides` passing; existing pixel/scene fixtures unchanged.
Contract: [contracts/guides-contract.md](contracts/guides-contract.md).
