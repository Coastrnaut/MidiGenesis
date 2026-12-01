# Quickstart: MG-436 Timeline navigation

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core\.timeline_|test_timeline_view" -j 16
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "core\.timeline_" -j 16
```

Expected: `timeline_navigation_check: OK` with printed large-fixture timings (measurements only) and
`test_timeline_view` passing. See [contracts/navigation-contract.md](contracts/navigation-contract.md).
