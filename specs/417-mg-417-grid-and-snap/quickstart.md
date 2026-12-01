# Quickstart: MG-417 validation

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core\.pianoroll_|test_layered_roll|timeline" -j 16
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "core\.pianoroll_|timeline" -j 16
```

Expected: `pianoroll_snap_check: OK` (prints the number of positions/ticks checked), `test_layered_roll_snap`
passing, earlier pianoroll tests unchanged. Contract: [contracts/snap-contract.md](contracts/snap-contract.md);
entities: [data-model.md](data-model.md).
