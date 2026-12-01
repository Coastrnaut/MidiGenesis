# Quickstart: MG-434 Track lanes

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core\.timeline_|test_timeline_view" -j 16
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "core\.timeline_" -j 16
```

Expected: `timeline_lanes_check: OK` (colour equality with the piano roll, density oracle, cue truth table, selection
property test) and `test_timeline_view` passing. See [contracts/lanes-contract.md](contracts/lanes-contract.md).
