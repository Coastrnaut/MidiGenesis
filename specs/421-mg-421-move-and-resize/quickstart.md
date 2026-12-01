# Quickstart: MG-421 validation

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core\.pianoroll_|test_layered_roll" -j 16
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "core\.pianoroll_" -j 16
```

Expected: `pianoroll_move_check: OK`, `test_layered_roll_move` passing; earlier pianoroll tests unchanged.
Contract: [contracts/move-resize-contract.md](contracts/move-resize-contract.md). Data: [data-model.md](data-model.md).
