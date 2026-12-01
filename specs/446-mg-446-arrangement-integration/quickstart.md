# Quickstart: MG-446 Arrangement integration

```powershell
cmake --build --preset windows-msvc-release -j 16
ctest --preset windows-msvc-release -j 16 -R "core.arrangement_integration|test_arrangement_integration|core\.|timeline|arrangement|region|overlay|compare"
cmake --build --preset windows-msvc-core-debug -j 16
ctest --preset windows-msvc-core-debug -R arrangement_integration
```

Expected: all pass; the core gate prints its measured timings and `arrangement_integration_check: OK`.
