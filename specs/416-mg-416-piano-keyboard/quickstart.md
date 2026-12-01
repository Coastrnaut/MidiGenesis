# Quickstart: MG-416 validation

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core\.pianoroll_|test_layered_roll" -j 16
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "core\.pianoroll_" -j 16
```

Expected: `pianoroll_keyboard_check: OK`, `keyboard oracle: 768 values compared, 0 mismatches` (128 pitches x 3
conventions x label + colour), `test_layered_roll_keyboard` passing; earlier pianoroll tests unchanged. Contract:
[contracts/keyboard-contract.md](contracts/keyboard-contract.md); entities: [data-model.md](data-model.md).
