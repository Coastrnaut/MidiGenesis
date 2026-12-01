# Quickstart: MG-433 Section markers

```powershell
cmake --preset windows-msvc
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -R "core\.timeline_|test_timeline_view" -j 16
cmake --preset windows-msvc-core
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R "core\.timeline_" -j 16
```

Expected: `timeline_markers_check: OK` (microsecond oracle, kind table, every-pixel hit oracle, draw list) and
`test_timeline_view` passing offscreen. See [contracts/markers-contract.md](contracts/markers-contract.md).
