# Quickstart: MG-426 Drum lanes

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "pianoroll_drums|layered_roll_drums|pianoroll_keyboard|layered_roll_keyboard" -j 16
cmake --preset windows-msvc-core; cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R pianoroll_drums
```

Expected: `pianoroll_drums_check: OK`, `drums oracle: 128 values compared, 0 mismatches`, test_layered_roll_drums
passes. Contract: [contracts/drums-contract.md](contracts/drums-contract.md).
