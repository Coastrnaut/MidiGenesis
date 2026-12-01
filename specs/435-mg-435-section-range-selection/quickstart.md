# Quickstart: MG-435 Section range selection

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core\.timeline_|test_timeline_view" -j 16
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "core\.timeline_" -j 16
```

Expected: `timeline_range_check: OK` and `test_timeline_view` passing. See
[contracts/range-contract.md](contracts/range-contract.md) and [data-model.md](data-model.md).
